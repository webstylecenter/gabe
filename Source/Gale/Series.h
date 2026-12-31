#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <sstream>

namespace Gale {
struct Series {
    struct Entry {std::string id,file;bool playable;};
    std::vector<Entry> levels;
    std::vector<std::string> completed;
    std::string current,selected;
    int index(const std::string& id) const {
        for(int i=0;i<int(levels.size());++i) if(levels[i].id==id)return i;
        return -1;
    }
    bool read(const std::string& data){
        std::istringstream input(data);
        std::string active,file,state;
        std::vector<Entry> list;
        if(!(input>>active))return false;
        while(input>>file){
            auto split=file.find('_');
            if(!(input>>state) || (state!="play" && state!="draft") || list.size()>=128 ||
               !split || split==std::string::npos || file.size()>80 ||
               file.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_")!=std::string::npos)return false;
            auto id=file.substr(0,split);
            for(auto& e:list)if(e.id==id)return false;
            list.push_back({id,file,state=="play"});
        }
        if(std::none_of(list.begin(),list.end(),[&](const Entry& e){return e.id==active;}))return false;
        levels=std::move(list);selected=active;
        return true;
    }
    bool seen(const std::string& id) const {
        return std::find(completed.begin(),completed.end(),id)!=completed.end();
    }
    void finish(){
        if(index(current)>=0 && !seen(current))completed.push_back(current);
    }
    int next(bool shuffle,unsigned draw){
        if(levels.empty())return -1;
        int from=index(current);
        finish();
        if(std::all_of(levels.begin(),levels.end(),[&](const Entry& e){return !e.playable || seen(e.id);}))
            completed.clear();
        std::vector<int> choices;
        for(int step=1;step<=int(levels.size());++step){
            int i=(from+step)%int(levels.size());
            if(!levels[i].playable)continue;
            if(!shuffle)return i;
            if(i!=from && !seen(levels[i].id))choices.push_back(i);
        }
        return choices.empty()?-1:choices[draw%choices.size()];
    }
};
}
