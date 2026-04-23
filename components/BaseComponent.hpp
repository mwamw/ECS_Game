#ifndef BASE_COMPONENT_HPP
#define BASE_COMPONENT_HPP

#include <bitset>
#include <cstddef>
using ComponentID = std::size_t;
inline ComponentID getUniqueComponentID(){
    static ComponentID id=0u;
    return id++;
}
template<class T> inline ComponentID getTypeComponentID(){
    static ComponentID typeID = getUniqueComponentID();
    return typeID;
}

constexpr std::size_t Max_Compentents = 32;

using ComponentBitSet = std::bitset<Max_Compentents>;

class BaseComponent{
    public:
        virtual ~BaseComponent(){};
};

#endif // BASE_COMPONENT_HPP