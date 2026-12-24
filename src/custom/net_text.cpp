#include "custom/net_text.hpp"

#include <cctype>
#include <set>
#include <utility>

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// "0-1" or "0>1" ("0->1" too), or a path like "0-1-2": its nodes, and whether it has a direction.
struct Written {
  std::vector<int> nodes;
  bool directed = false;
};

// A number of up to 6 digits at `at`, moving past it; -1 if there are no digits.
int Digits(const std::string& text, std::size_t& at) {
  const std::size_t first = at;
  while (at < text.size() && std::isdigit(static_cast<unsigned char>(text[at]))) ++at;
  if (at == first) return -1;
  return at - first > 6 ? 999999 : std::stoi(text.substr(first, at - first));
}

std::optional<Written> Parse(const std::string& text) {
  Written w;
  std::size_t at = 0;
  for (;;) {
    const int v = Digits(text, at);
    if (v < 0) return std::nullopt;
    w.nodes.push_back(v);
    if (at == text.size()) break;
    bool arrow = text[at] == '>';
    if (text.compare(at, 2, "->") == 0) {
      arrow = true;
      ++at;
    } else if (!arrow && text[at] != '-') {
      return std::nullopt;
    }
    ++at;
    if (w.nodes.size() > 1 && arrow != w.directed) return std::nullopt;  // 0-1>2 mixes them
    w.directed = arrow;
  }
  if (w.nodes.size() < 2) return std::nullopt;
  return w;
}

bool Number(const std::string& text) {
  return !text.empty() && text.find_first_not_of("0123456789") == std::string::npos;
}

}  // namespace

std::vector<Form::Key> NetKeys(const NetRules& rules) {
  if (rules.weighted)
    return {{"nodes", "how many nodes: they are numbered from 0"},
            {"edges", rules.directed ? "the arcs, as 0>1:4 for one from 0 to 1 weighing 4"
                                     : "the edges, as 0-1:4 for one joining 0 and 1, weighing 4"}};
  return {{"nodes", "how many nodes: they are numbered from 0"},
          {"edges", rules.directed ? "the arcs, as 0>1 for one from 0 to 1"
                                   : "the edges, as 0-1 for one joining 0 and 1"}};
}

std::optional<Net> ReadNet(Form& f, const NetRules& rules) {
  const auto n = f.Int("nodes", 1, rules.most_nodes, rules.why_most);
  const Form::Field* edges = f.Need("edges");
  if (!n || !edges) return std::nullopt;
  Net net;
  net.n = *n;
  net.directed = rules.directed;
  net.weighted = rules.weighted;
  const char join = rules.directed ? '>' : '-';
  std::set<std::pair<int, int>> given;
  bool both_ways = false;
  std::vector<std::string> wrong;  // edges written the other way, rewritten
  int wrong_line = 0;
  std::string wrong_first, wrong_plain;
  const auto& tokens = edges->tokens;
  for (std::size_t k = 0; k < tokens.size(); ++k) {
    const Form::Token& token = tokens[k];
    const std::string shown = "`" + Shown(token.text) + "`";
    if (k + 2 < tokens.size() && Number(token.text) && Number(tokens[k + 2].text) &&
        (tokens[k + 1].text == "-" || tokens[k + 1].text == ">" || tokens[k + 1].text == "->")) {
      f.Refuse(token.line, "`" + token.text + " " + tokens[k + 1].text + " " + tokens[k + 2].text +
                               "`: write an edge with no spaces in it, as " + token.text + join + tokens[k + 2].text +
                               ".");
      k += 2;
      continue;
    }
    if (k + 1 < tokens.size() && Number(token.text) && Number(tokens[k + 1].text)) {
      f.Refuse(token.line, "`" + token.text + " " + tokens[k + 1].text + "`: join the two nodes of an edge with " +
                               (rules.directed ? "a >" : "a dash") + ", as " + token.text + join + tokens[k + 1].text +
                               ".");
      ++k;
      continue;
    }
    const std::size_t colon = token.text.find(':');
    const std::string edge = token.text.substr(0, colon);
    if (colon != std::string::npos && !rules.weighted && Parse(edge)) {
      f.Refuse(token.line, shown + " has a weight, but these edges have none: write " + edge + ".");
      continue;
    }
    int weight = 1;
    if (rules.weighted && Parse(edge)) {
      const std::string after = colon == std::string::npos ? "" : token.text.substr(colon + 1);
      std::size_t at = after.size() > 1 && after[0] == '-' ? 1 : 0;
      const int digits = Digits(after, at);
      if (colon == std::string::npos) {
        f.Refuse(token.line, shown + " has no weight: write it after a colon, as " + edge + ":" +
                                 S(std::max(rules.lightest, 1)) + ".");
        continue;
      }
      if (digits < 0 || at != after.size()) {
        f.Refuse(token.line, shown + ": the weight after the colon must be a whole number, as " + edge + ":" +
                                 S(std::max(rules.lightest, 1)) + ".");
        continue;
      }
      weight = after[0] == '-' ? -digits : digits;
      if (weight < rules.lightest || weight > rules.heaviest) {
        const bool light = weight < rules.lightest && *rules.why_light;
        f.Refuse(token.line, shown + ": the weight " + S(weight) + " is not between " + S(rules.lightest) + " and " +
                                 S(rules.heaviest) + ": " + (light ? rules.why_light : rules.why_weight) + ".");
        continue;
      }
    }
    const auto w = Parse(edge);
    if (w && w->nodes.size() > 2 && w->directed == rules.directed) {
      std::string pairs;
      for (std::size_t i = 0; i + 1 < w->nodes.size(); ++i)
        pairs += (i ? " " : "") + S(w->nodes[i]) + join + S(w->nodes[i + 1]);
      f.Refuse(token.line, shown + " is a path, not one edge: write each of its edges, as " + pairs + ".");
      continue;
    }
    if (!w || w->nodes.size() > 2) {
      f.Refuse(token.line, rules.directed
                               ? shown + " is not an arc: write the node it leaves, >, and the node it enters, as 0>1."
                               : shown + " is not an edge: write the two nodes it joins with a dash, as 0-1.");
      continue;
    }
    const int from = w->nodes[0], to = w->nodes[1];
    const std::string plain = S(from) + join + S(to);
    bool missing = false;
    for (int v : {from, to})
      if (v >= net.n && !missing) {
        missing = true;
        f.Refuse(token.line, shown + ": there is no node " + S(v) + "; with nodes: " + S(net.n) + " they are 0 to " +
                                 S(net.n - 1) + ".");
      }
    if (missing) continue;
    if (from == to) {
      f.Refuse(token.line, shown + " loops " + S(from) + " back to itself, which the picture can't draw; " +
                               rules.loop);
      continue;
    }
    if (w->directed != rules.directed) {  // said once below: it is often every edge, copied from elsewhere
      if (wrong.empty()) wrong_line = token.line, wrong_first = shown, wrong_plain = plain;
      wrong.push_back(plain);
      continue;
    }
    const std::pair<int, int> pair = rules.directed ? std::pair{from, to}
                                                    : std::pair{std::min(from, to), std::max(from, to)};
    if (!given.insert(pair).second) {
      f.Refuse(token.line, rules.directed || pair == std::pair{from, to}
                               ? shown + " is given twice: one line can't show two."
                               : shown + " is the edge " + S(pair.first) + "-" + S(pair.second) +
                                     " again: an edge joins both ways.");
      continue;
    }
    if (rules.directed && !both_ways && given.count({to, from})) {
      both_ways = true;
      f.Note(token.line, S(to) + ">" + S(from) + " and " + plain +
                             " go both ways: a cycle of two, drawn as one line with a head at each end" +
                             (rules.weighted ? ", each weight on the half by its own head." : "."));
    }
    net.arcs.push_back({from, to, weight});
  }
  if (!wrong.empty()) {
    const std::string which =
        wrong_first + (wrong.size() > 1 ? " and " + S(static_cast<int>(wrong.size()) - 1) + " more" : "");
    const bool one = wrong.size() == 1;
    f.Refuse(wrong_line, rules.directed ? which + (one ? " has" : " have") +
                                              " no direction, but these arcs go one way: write " + wrong_plain +
                                              " for an arc from " + wrong_plain.substr(0, wrong_plain.find('>')) +
                                              " to " + wrong_plain.substr(wrong_plain.find('>') + 1) + "."
                                        : which + (one ? " has" : " have") +
                                              " a direction, but these edges go both ways: write " +
                                              (one ? wrong_plain : "each with a dash, as " + wrong_plain) + ".");
  }
  if (!f.Ok()) return std::nullopt;
  Place(net);
  return net;
}

std::string NetText(const Net& net) {
  std::string edges;
  for (const auto& arc : net.arcs)
    edges += (edges.empty() ? "" : " ") + S(arc.from) + (net.directed ? ">" : "-") + S(arc.to) +
             (net.weighted ? ":" + S(arc.weight) : "");
  return "nodes: " + S(net.n) + "\nedges: " + edges;
}

std::string Names(const std::vector<int>& nodes) {
  std::string out;
  for (std::size_t k = 0; k < nodes.size(); ++k)
    out += (k == 0 ? "" : k + 1 == nodes.size() ? " and " : ", ") + S(nodes[k]);
  return out;
}

}  // namespace algoviz
