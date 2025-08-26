#pragma once

#include <nlohmann/json.hpp>

namespace messages {
inline nlohmann::json get_mavlink_vehicle_t_msg() {
    return nlohmann::json{
        { "data", nlohmann::json{
            { "ICAO_address", 4219418 },   // 0x4066CA
            { "lat", 559533000 },          // degE7
            { "lon", -31883000 },          // degE7
            { "altitude", 3500000 },       // mm
            { "heading", 27000 },          // cdeg
            { "hor_velocity", 12860 },     // cm/s
            { "ver_velocity", -250 },      // cm/s
            { "flags", 63 },
            { "squawk", 7000 },
            { "altitude_type", 0 },
            { "callsign", "BAW1234" },
            { "emitter_type", 3 },
            { "tslc", 1 }
        }}
    };
}

inline nlohmann::json build_identification_msg() {
    return nlohmann::json{
        { "data", nlohmann::json{
            { "message_type",        0x4449 },
            { "target_network",      0 },
            { "target_system",       1 },
            { "target_component",    0 },

            { "primaryMajorVersion", 1 },
            { "primaryMinorVersion", 3 },
            { "primaryBuildVersion", 4 },
            { "primaryFwId",         0x38 },
            { "primaryHwId",         0x21 },
            { "primarySerialNumber", "0x3c002d0004513633" },
            { "primaryCRC",          "0x0cff7fb4" },
            { "primaryFwPartNumber", "UAV-1002029-007" },

            { "secondaryMajorVersion",  0xFF },
            { "secondaryMinorVersion",  0xFF },
            { "secondaryBuildVersion",  0xFF },
            { "secondaryFwId",          0xFF },
            { "secondaryHwId",          0xFF },
            { "secondarySerialNumber",  "0xFFFFFFFFFFFFFFFF" },
            { "secondaryCRC",           "0xFFFFFFFF" },
            { "secondaryFwPartNumber",  "" }
        }}
    };
}

inline nlohmann::json build_alternate_identification_msg() {
    return nlohmann::json{
        { "data", nlohmann::json{
            { "message_type",        0x4449 },
            { "target_network",      1 },
            { "target_system",       1 },
            { "target_component",    0 },

            { "primaryMajorVersion", 1 },
            { "primaryMinorVersion", 3 },
            { "primaryBuildVersion", 4 },
            { "primaryFwId",         0x38 },
            { "primaryHwId",         0x21 },
            { "primarySerialNumber", "0x5g435f2403262673" },
            { "primaryCRC",          "0xf39f0fb4" },
            { "primaryFwPartNumber", "UAV-9999999-099" },

            { "secondaryMajorVersion",  0xFF },
            { "secondaryMinorVersion",  0xFF },
            { "secondaryBuildVersion",  0xFF },
            { "secondaryFwId",          0xFF },
            { "secondaryHwId",          0xFF },
            { "secondarySerialNumber",  "0xAAAAAAAAAAAAAAA" },
            { "secondaryCRC",           "0xAAAAAAAA" },
            { "secondaryFwPartNumber",  "" }
        }}
    };
}
}  // namespace messages