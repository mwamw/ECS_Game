#pragma once

#include <cctype>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <glm/glm.hpp>

struct SceneModelData {
    std::string name;
    bool active = true;
    std::string modelID;
    std::string modelPath;
    bool useTexture = true;
    glm::vec3 position {0.0f};
    glm::vec3 rotation {0.0f};
    glm::vec3 scale {1.0f};
    glm::vec3 albedo {0.5f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    float ao = 1.0f;
};

struct SceneParallelLightData {
    std::string name;
    bool active = true;
    glm::vec3 direction {-0.2f, -1.0f, -0.3f};
    glm::vec3 ambient {0.2f};
    glm::vec3 diffuse {0.8f};
    glm::vec3 specular {1.0f};
};

struct ScenePointLightData {
    std::string name;
    bool active = true;
    glm::vec3 position {0.0f, 2.0f, 2.0f};
    glm::vec3 ambient {0.1f};
    glm::vec3 diffuse {1.0f};
    glm::vec3 specular {1.0f};
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
};

struct SceneSpotLightData {
    std::string name;
    bool active = true;
    glm::vec3 position {0.0f, 2.0f, 2.0f};
    glm::vec3 direction {0.0f, -1.0f, 0.0f};
    glm::vec3 ambient {0.05f};
    glm::vec3 diffuse {1.0f};
    glm::vec3 specular {1.0f};
    float cutOff = 0.91f;
    float outerCutOff = 0.82f;
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
};

struct SceneFileData {
    std::vector<SceneModelData> models;
    std::vector<SceneParallelLightData> parallelLights;
    std::vector<ScenePointLightData> pointLights;
    std::vector<SceneSpotLightData> spotLights;
};

namespace scene_io {
namespace detail {

inline std::string trim(std::string value) {
    const size_t start = value.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    const size_t end = value.find_last_not_of(" \t\r\n");
    return value.substr(start, end - start + 1);
}

inline std::string escapeJson(std::string_view input) {
    std::string output;
    output.reserve(input.size() + 8);
    for (char c : input) {
        switch (c) {
            case '\\': output += "\\\\"; break;
            case '"': output += "\\\""; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += c; break;
        }
    }
    return output;
}

inline std::string quote(std::string_view input) {
    return "\"" + escapeJson(input) + "\"";
}

inline std::string vec3ToJson(const glm::vec3& value) {
    std::ostringstream oss;
    oss << "[" << value.x << ", " << value.y << ", " << value.z << "]";
    return oss.str();
}

inline size_t findMatching(std::string_view text, size_t openPos, char openChar, char closeChar) {
    bool inString = false;
    int depth = 0;
    for (size_t i = openPos; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '"' && (i == 0 || text[i - 1] != '\\')) {
            inString = !inString;
        }
        if (inString) {
            continue;
        }
        if (c == openChar) {
            ++depth;
        } else if (c == closeChar) {
            --depth;
            if (depth == 0) {
                return i;
            }
        }
    }
    return std::string::npos;
}

inline std::optional<std::string> extractRawValue(std::string_view object, std::string_view key) {
    const std::string token = "\"" + std::string(key) + "\"";
    const size_t keyPos = object.find(token);
    if (keyPos == std::string::npos) {
        return std::nullopt;
    }
    const size_t colonPos = object.find(':', keyPos + token.size());
    if (colonPos == std::string::npos) {
        return std::nullopt;
    }

    size_t valueStart = colonPos + 1;
    while (valueStart < object.size() && std::isspace(static_cast<unsigned char>(object[valueStart]))) {
        ++valueStart;
    }
    if (valueStart >= object.size()) {
        return std::nullopt;
    }

    if (object[valueStart] == '"') {
        size_t end = valueStart + 1;
        while (end < object.size()) {
            if (object[end] == '"' && object[end - 1] != '\\') {
                break;
            }
            ++end;
        }
        if (end >= object.size()) {
            return std::nullopt;
        }
        return std::string(object.substr(valueStart, end - valueStart + 1));
    }

    if (object[valueStart] == '{') {
        const size_t end = findMatching(object, valueStart, '{', '}');
        if (end == std::string::npos) {
            return std::nullopt;
        }
        return std::string(object.substr(valueStart, end - valueStart + 1));
    }

    if (object[valueStart] == '[') {
        const size_t end = findMatching(object, valueStart, '[', ']');
        if (end == std::string::npos) {
            return std::nullopt;
        }
        return std::string(object.substr(valueStart, end - valueStart + 1));
    }

    size_t valueEnd = valueStart;
    while (valueEnd < object.size() && object[valueEnd] != ',' && object[valueEnd] != '\n' && object[valueEnd] != '}') {
        ++valueEnd;
    }
    return trim(std::string(object.substr(valueStart, valueEnd - valueStart)));
}

inline std::optional<std::string> extractString(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw || raw->size() < 2 || raw->front() != '"' || raw->back() != '"') {
        return std::nullopt;
    }
    return raw->substr(1, raw->size() - 2);
}

inline std::optional<bool> extractBool(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw) {
        return std::nullopt;
    }
    if (*raw == "true") {
        return true;
    }
    if (*raw == "false") {
        return false;
    }
    return std::nullopt;
}

inline std::optional<float> extractFloat(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw) {
        return std::nullopt;
    }
    try {
        return std::stof(*raw);
    } catch (...) {
        return std::nullopt;
    }
}

inline std::optional<glm::vec3> extractVec3(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw || raw->size() < 5 || raw->front() != '[' || raw->back() != ']') {
        return std::nullopt;
    }
    std::stringstream ss(raw->substr(1, raw->size() - 2));
    std::string item;
    float values[3] = {};
    int index = 0;
    while (std::getline(ss, item, ',') && index < 3) {
        try {
            values[index++] = std::stof(trim(item));
        } catch (...) {
            return std::nullopt;
        }
    }
    if (index != 3) {
        return std::nullopt;
    }
    return glm::vec3(values[0], values[1], values[2]);
}

inline std::optional<std::string> extractObject(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw || raw->empty() || raw->front() != '{' || raw->back() != '}') {
        return std::nullopt;
    }
    return raw;
}

inline std::optional<std::string> extractArray(std::string_view object, std::string_view key) {
    auto raw = extractRawValue(object, key);
    if (!raw || raw->empty() || raw->front() != '[' || raw->back() != ']') {
        return std::nullopt;
    }
    return raw;
}

inline std::vector<std::string> splitTopLevelObjects(std::string_view arrayText) {
    std::vector<std::string> objects;
    bool inString = false;
    int depth = 0;
    size_t objectStart = std::string::npos;
    for (size_t i = 0; i < arrayText.size(); ++i) {
        const char c = arrayText[i];
        if (c == '"' && (i == 0 || arrayText[i - 1] != '\\')) {
            inString = !inString;
        }
        if (inString) {
            continue;
        }
        if (c == '{') {
            if (depth == 0) {
                objectStart = i;
            }
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0 && objectStart != std::string::npos) {
                objects.emplace_back(arrayText.substr(objectStart, i - objectStart + 1));
                objectStart = std::string::npos;
            }
        }
    }
    return objects;
}

}  // namespace detail

inline bool saveScene(const SceneFileData& data, const std::filesystem::path& path) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    if (!out.is_open()) {
        return false;
    }

    out << "{\n";
    out << "  \"scene_name\": " << detail::quote(path.stem().string()) << ",\n";
    out << "  \"models\": [\n";
    for (size_t i = 0; i < data.models.size(); ++i) {
        const auto& model = data.models[i];
        out << "    {\n";
        out << "      \"name\": " << detail::quote(model.name) << ",\n";
        out << "      \"active\": " << (model.active ? "true" : "false") << ",\n";
        out << "      \"model_id\": " << detail::quote(model.modelID) << ",\n";
        out << "      \"model_path\": " << detail::quote(model.modelPath) << ",\n";
        out << "      \"use_texture\": " << (model.useTexture ? "true" : "false") << ",\n";
        out << "      \"position\": " << detail::vec3ToJson(model.position) << ",\n";
        out << "      \"rotation\": " << detail::vec3ToJson(model.rotation) << ",\n";
        out << "      \"scale\": " << detail::vec3ToJson(model.scale) << ",\n";
        out << "      \"material\": {\n";
        out << "        \"albedo\": " << detail::vec3ToJson(model.albedo) << ",\n";
        out << "        \"metallic\": " << model.metallic << ",\n";
        out << "        \"roughness\": " << model.roughness << ",\n";
        out << "        \"ao\": " << model.ao << "\n";
        out << "      }\n";
        out << "    }" << (i + 1 < data.models.size() ? "," : "") << "\n";
    }
    out << "  ],\n";
    out << "  \"parallel_lights\": [\n";
    for (size_t i = 0; i < data.parallelLights.size(); ++i) {
        const auto& light = data.parallelLights[i];
        out << "    {\n";
        out << "      \"name\": " << detail::quote(light.name) << ",\n";
        out << "      \"active\": " << (light.active ? "true" : "false") << ",\n";
        out << "      \"direction\": " << detail::vec3ToJson(light.direction) << ",\n";
        out << "      \"ambient\": " << detail::vec3ToJson(light.ambient) << ",\n";
        out << "      \"diffuse\": " << detail::vec3ToJson(light.diffuse) << ",\n";
        out << "      \"specular\": " << detail::vec3ToJson(light.specular) << "\n";
        out << "    }" << (i + 1 < data.parallelLights.size() ? "," : "") << "\n";
    }
    out << "  ],\n";
    out << "  \"point_lights\": [\n";
    for (size_t i = 0; i < data.pointLights.size(); ++i) {
        const auto& light = data.pointLights[i];
        out << "    {\n";
        out << "      \"name\": " << detail::quote(light.name) << ",\n";
        out << "      \"active\": " << (light.active ? "true" : "false") << ",\n";
        out << "      \"position\": " << detail::vec3ToJson(light.position) << ",\n";
        out << "      \"ambient\": " << detail::vec3ToJson(light.ambient) << ",\n";
        out << "      \"diffuse\": " << detail::vec3ToJson(light.diffuse) << ",\n";
        out << "      \"specular\": " << detail::vec3ToJson(light.specular) << ",\n";
        out << "      \"constant\": " << light.constant << ",\n";
        out << "      \"linear\": " << light.linear << ",\n";
        out << "      \"quadratic\": " << light.quadratic << "\n";
        out << "    }" << (i + 1 < data.pointLights.size() ? "," : "") << "\n";
    }
    out << "  ],\n";
    out << "  \"spot_lights\": [\n";
    for (size_t i = 0; i < data.spotLights.size(); ++i) {
        const auto& light = data.spotLights[i];
        out << "    {\n";
        out << "      \"name\": " << detail::quote(light.name) << ",\n";
        out << "      \"active\": " << (light.active ? "true" : "false") << ",\n";
        out << "      \"position\": " << detail::vec3ToJson(light.position) << ",\n";
        out << "      \"direction\": " << detail::vec3ToJson(light.direction) << ",\n";
        out << "      \"ambient\": " << detail::vec3ToJson(light.ambient) << ",\n";
        out << "      \"diffuse\": " << detail::vec3ToJson(light.diffuse) << ",\n";
        out << "      \"specular\": " << detail::vec3ToJson(light.specular) << ",\n";
        out << "      \"cut_off\": " << light.cutOff << ",\n";
        out << "      \"outer_cut_off\": " << light.outerCutOff << ",\n";
        out << "      \"constant\": " << light.constant << ",\n";
        out << "      \"linear\": " << light.linear << ",\n";
        out << "      \"quadratic\": " << light.quadratic << "\n";
        out << "    }" << (i + 1 < data.spotLights.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    return true;
}

inline std::optional<SceneFileData> loadScene(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return std::nullopt;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    const std::string text = buffer.str();

    SceneFileData data;

    if (auto array = detail::extractArray(text, "models")) {
        for (const auto& object : detail::splitTopLevelObjects(*array)) {
            SceneModelData model;
            if (auto value = detail::extractString(object, "name")) model.name = *value;
            if (auto value = detail::extractBool(object, "active")) model.active = *value;
            if (auto value = detail::extractString(object, "model_id")) model.modelID = *value;
            if (auto value = detail::extractString(object, "model_path")) model.modelPath = *value;
            if (auto value = detail::extractBool(object, "use_texture")) model.useTexture = *value;
            if (auto value = detail::extractVec3(object, "position")) model.position = *value;
            if (auto value = detail::extractVec3(object, "rotation")) model.rotation = *value;
            if (auto value = detail::extractVec3(object, "scale")) model.scale = *value;
            if (auto material = detail::extractObject(object, "material")) {
                if (auto value = detail::extractVec3(*material, "albedo")) model.albedo = *value;
                if (auto value = detail::extractFloat(*material, "metallic")) model.metallic = *value;
                if (auto value = detail::extractFloat(*material, "roughness")) model.roughness = *value;
                if (auto value = detail::extractFloat(*material, "ao")) model.ao = *value;
            }
            if (!model.modelID.empty() && !model.modelPath.empty()) {
                data.models.push_back(model);
            }
        }
    }

    if (auto array = detail::extractArray(text, "parallel_lights")) {
        for (const auto& object : detail::splitTopLevelObjects(*array)) {
            SceneParallelLightData light;
            if (auto value = detail::extractString(object, "name")) light.name = *value;
            if (auto value = detail::extractBool(object, "active")) light.active = *value;
            if (auto value = detail::extractVec3(object, "direction")) light.direction = *value;
            if (auto value = detail::extractVec3(object, "ambient")) light.ambient = *value;
            if (auto value = detail::extractVec3(object, "diffuse")) light.diffuse = *value;
            if (auto value = detail::extractVec3(object, "specular")) light.specular = *value;
            data.parallelLights.push_back(light);
        }
    }

    if (auto array = detail::extractArray(text, "point_lights")) {
        for (const auto& object : detail::splitTopLevelObjects(*array)) {
            ScenePointLightData light;
            if (auto value = detail::extractString(object, "name")) light.name = *value;
            if (auto value = detail::extractBool(object, "active")) light.active = *value;
            if (auto value = detail::extractVec3(object, "position")) light.position = *value;
            if (auto value = detail::extractVec3(object, "ambient")) light.ambient = *value;
            if (auto value = detail::extractVec3(object, "diffuse")) light.diffuse = *value;
            if (auto value = detail::extractVec3(object, "specular")) light.specular = *value;
            if (auto value = detail::extractFloat(object, "constant")) light.constant = *value;
            if (auto value = detail::extractFloat(object, "linear")) light.linear = *value;
            if (auto value = detail::extractFloat(object, "quadratic")) light.quadratic = *value;
            data.pointLights.push_back(light);
        }
    }

    if (auto array = detail::extractArray(text, "spot_lights")) {
        for (const auto& object : detail::splitTopLevelObjects(*array)) {
            SceneSpotLightData light;
            if (auto value = detail::extractString(object, "name")) light.name = *value;
            if (auto value = detail::extractBool(object, "active")) light.active = *value;
            if (auto value = detail::extractVec3(object, "position")) light.position = *value;
            if (auto value = detail::extractVec3(object, "direction")) light.direction = *value;
            if (auto value = detail::extractVec3(object, "ambient")) light.ambient = *value;
            if (auto value = detail::extractVec3(object, "diffuse")) light.diffuse = *value;
            if (auto value = detail::extractVec3(object, "specular")) light.specular = *value;
            if (auto value = detail::extractFloat(object, "cut_off")) light.cutOff = *value;
            if (auto value = detail::extractFloat(object, "outer_cut_off")) light.outerCutOff = *value;
            if (auto value = detail::extractFloat(object, "constant")) light.constant = *value;
            if (auto value = detail::extractFloat(object, "linear")) light.linear = *value;
            if (auto value = detail::extractFloat(object, "quadratic")) light.quadratic = *value;
            data.spotLights.push_back(light);
        }
    }

    return data;
}

}  // namespace scene_io
