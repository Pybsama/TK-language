#pragma once

#include "types.hxx"
#include "tkc_frontend/common/sourcepos.hxx"

#include <map>
#include <optional>
#include <cstdint>

// GST - Global Symbol Table
namespace gor {
    using ObjectID = uint64_t;
};

struct object {
    types type;
    SourceLocation location; 
};

class GOR {
    private:
    std::map<gor::ObjectID, object> objects;

    public:
    std::optional<SourceLocation> get_location(
    gor::ObjectID id
    ) const;
    gor::ObjectID add_object(object obj);
    bool find_object(gor::ObjectID id); // If return true, object has in objects
    const std::optional<object> get_object(gor::ObjectID id);
};

using gor_make = GOR;
gor_make global_object_register;