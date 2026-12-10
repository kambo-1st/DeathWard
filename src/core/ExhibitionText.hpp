#pragma once
#include "platform/Assets.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace dw {
// Presentation only: canonical content IDs, mechanics fingerprints and saves
// remain intact. Match whole phrases before wrapping text or measuring buttons.
class ExhibitionText {
public:
    ExhibitionText() {
        std::ifstream file(sourceAssetDirectory()/"gds/presentation.txt");
        if(!file)throw std::runtime_error("Missing GDS presentation names");
        std::string line;
        while(std::getline(file,line)) {
            std::istringstream row(line);row>>std::ws;
            if(row.eof()||row.peek()=='#')continue;
            Rule rule;
            if(!(row>>std::quoted(rule.from)>>std::quoted(rule.to))||rule.from.empty()||rule.to.empty())
                throw std::runtime_error("Invalid GDS presentation rule");
            row>>std::ws;if(!row.eof())throw std::runtime_error("Unexpected GDS presentation data");
            rule.from=lower(rule.from);rules_.push_back(std::move(rule));
        }
        std::stable_sort(rules_.begin(),rules_.end(),[](const auto &a,const auto &b){return a.from.size()>b.from.size();});
        if(rules_.empty())throw std::runtime_error("Empty GDS presentation names");
    }
    std::string operator()(const std::string &text) const {
        const auto folded=lower(text);
        std::string result;
        for(size_t i=0;i<text.size();) {
            const Rule *match=nullptr;
            for(const auto &rule:rules_) {
                const size_t end=i+rule.from.size();
                if(folded.compare(i,rule.from.size(),rule.from)==0&&
                   (i==0||!word(text[i-1]))&&(end==text.size()||!word(text[end]))) {match=&rule;break;}
            }
            if(!match){result+=text[i++];continue;}
            // Preserve all-caps HUD notices; mixed case uses the authored name.
            const auto part=text.substr(i,match->from.size());
            const bool caps=std::none_of(part.begin(),part.end(),[](unsigned char c){return std::islower(c);});
            auto replacement=match->to;
            if(caps)for(auto &c:replacement)c=char(std::toupper(static_cast<unsigned char>(c)));
            result+=replacement;i+=match->from.size();
        }
        return result;
    }
private:
    struct Rule {std::string from,to;};
    std::vector<Rule> rules_;
    static bool word(unsigned char c){return std::isalnum(c)||c=='_';}
    static std::string lower(std::string text){for(auto &c:text)c=char(std::tolower(static_cast<unsigned char>(c)));return text;}
};
inline std::string exhibitionText(const std::string &text) {
    static const ExhibitionText names;
    return names(text);
}
}
