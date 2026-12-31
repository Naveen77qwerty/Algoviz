#!/bin/sh
# Installs Algoviz, or updates it if it is already installed:
#
#   curl -fsSL https://raw.githubusercontent.com/Naveen77qwerty/Algoviz/main/install.sh | sh
#
# It clones the repository into ~/.local/share/algoviz, builds it there (the app reads the C and
# C++ files from that folder as it runs), and links ~/.local/bin/algoviz to it. Nothing needs root.
# To remove it again:
#
#   curl -fsSL https://raw.githubusercontent.com/Naveen77qwerty/Algoviz/main/install.sh | sh -s -- --uninstall
#
# These change where it comes from and where it goes:
#   ALGOVIZ_REPO    the repository to clone (default: the GitHub one)
#   ALGOVIZ_BRANCH  the branch to build (default: main)
#   ALGOVIZ_HOME    the folder it is cloned and built in (default: ~/.local/share/algoviz)
#   ALGOVIZ_BIN     the folder the algoviz command goes in (default: ~/.local/bin)
set -eu

repo="${ALGOVIZ_REPO:-https://github.com/Naveen77qwerty/Algoviz.git}"
branch="${ALGOVIZ_BRANCH:-main}"
home_dir="${ALGOVIZ_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/algoviz}"
bin_dir="${ALGOVIZ_BIN:-$HOME/.local/bin}"

say() { printf '\033[1;36m==>\033[0m %s\n' "$*"; }
fail() {
  printf '\033[1;31merror:\033[0m %s\n' "$*" >&2
  exit 1
}
# Whether the folder is a clone this script made (it marks its clones), so it never updates or
# removes anything else.
ours() { [ -d "$home_dir/.git" ] && [ "$(git -C "$home_dir" config --get algoviz.installer 2>/dev/null)" = yes ]; }

if [ "${1:-}" = "--uninstall" ]; then
  # only what this script made: the link, if it points into the install folder, and that folder
  if [ -L "$bin_dir/algoviz" ] && [ "$(readlink "$bin_dir/algoviz")" = "$home_dir/build/algoviz" ]; then
    rm "$bin_dir/algoviz"
  fi
  if ours; then rm -rf "$home_dir"
  elif [ -e "$home_dir" ]; then fail "$home_dir was not made by this script, so it is left alone."
  fi
  say "Algoviz is uninstalled."
  exit 0
fi
[ $# -eq 0 ] || fail "unknown option: $1 (the only one is --uninstall)"

# What to install a missing tool with, for the message.
hint() {
  if command -v apt-get >/dev/null 2>&1; then echo "sudo apt-get install -y $1"
  elif command -v dnf >/dev/null 2>&1; then echo "sudo dnf install -y $2"
  elif command -v pacman >/dev/null 2>&1; then echo "sudo pacman -S --needed $3"
  elif command -v brew >/dev/null 2>&1; then echo "brew install $4"
  else echo "your package manager"
  fi
}
need() {  # command, then its package for apt, dnf, pacman and brew
  command -v "$1" >/dev/null 2>&1 || fail "$1 is not installed. Install it with: $(hint "$2" "$3" "$4" "$5")"
}

need git git git git git
need cmake cmake cmake cmake cmake
version=$(cmake --version | sed -n 's/^cmake version \([0-9]*\)\.\([0-9]*\).*/\1 \2/p')
set -- $version
if [ "${1:-0}" -lt 3 ] || { [ "${1:-0}" -eq 3 ] && [ "${2:-0}" -lt 22 ]; }; then
  fail "CMake 3.22 or newer is needed; this is $(cmake --version | head -n 1).
Get a newer one from https://cmake.org/download/ or with: pip install --user cmake"
fi
set --
if [ -z "${CXX:-}" ]; then
  for c in c++ g++ clang++; do
    if command -v "$c" >/dev/null 2>&1; then CXX=$c && break; fi
  done
fi
[ -n "${CXX:-}" ] || fail "no C++ compiler found. Install one with: $(hint g++ gcc-c++ gcc gcc)"
export CXX
# C++20 is needed: GCC 11, Clang 14 or newer
probe=$(mktemp -d)
trap 'rm -rf "$probe"' EXIT
printf '%s\n' '#include <compare>' '#include <ranges>' \
  'int main() { return std::ranges::empty(" ") ? 1 : 0; }' > "$probe/t.cpp"
"$CXX" -std=c++20 "$probe/t.cpp" -o "$probe/t" >/dev/null 2>&1 ||
  fail "$CXX cannot build C++20 (GCC 11 or Clang 14 and newer can). Set CXX to a newer compiler and run this again."
if command -v ninja >/dev/null 2>&1; then generator=Ninja
elif command -v make >/dev/null 2>&1; then generator="Unix Makefiles"
else fail "neither ninja nor make is installed. Install one with: $(hint ninja-build ninja-build ninja ninja)"
fi

if ours; then
  say "Updating $home_dir"
  git -C "$home_dir" fetch --depth 1 origin "$branch"
  git -C "$home_dir" checkout -q -f -B "$branch" FETCH_HEAD  # the folder is ours: local edits go
elif [ -e "$home_dir" ]; then
  fail "$home_dir is in the way and was not made by this script. Move it, or set ALGOVIZ_HOME to another folder."
else
  say "Cloning $repo into $home_dir"
  mkdir -p "$(dirname "$home_dir")"
  git clone --depth 1 --branch "$branch" "$repo" "$home_dir"
  git -C "$home_dir" config algoviz.installer yes
fi

# Tests are left out: they need GoogleTest and take far longer to build than the app.
say "Building with $CXX and $generator (the first build downloads FTXUI and takes a few minutes)"
cmake -S "$home_dir" -B "$home_dir/build" -G "$generator" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  -DALGOVIZ_WERROR=OFF >/dev/null
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
cmake --build "$home_dir/build" --target algoviz --parallel "$jobs"

mkdir -p "$bin_dir"
ln -sf "$home_dir/build/algoviz" "$bin_dir/algoviz"
say "Installed: $bin_dir/algoviz"

case ":$PATH:" in
  *":$bin_dir:"*) say "Run it with: algoviz" ;;
  *)
    say "$bin_dir is not on your PATH yet. Add it, then open a new terminal and run algoviz:"
    echo "    bash:  echo 'export PATH=\"$bin_dir:\$PATH\"' >> ~/.bashrc"
    echo "    zsh:   echo 'export PATH=\"$bin_dir:\$PATH\"' >> ~/.zshrc"
    echo "    fish:  fish_add_path $bin_dir"
    ;;
esac
