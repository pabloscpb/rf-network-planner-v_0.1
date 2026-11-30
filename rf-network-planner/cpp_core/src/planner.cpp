#include "planner.hpp"
#include "propagation.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace rf {
namespace {
struct Json;
using JsonArray = std::vector<std::shared_ptr<Json>>;
using JsonObject = std::map<std::string, std::shared_ptr<Json>>;
struct Json {
    std::variant<std::nullptr_t, bool, double, std::string, JsonArray, JsonObject> value;
};

class JsonParser {
    const std::string& text_;
    size_t pos_ = 0;

    void whitespace() {
        while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\t' ||
               text_[pos_] == '\n' || text_[pos_] == '\r')) ++pos_;
    }
    void expect(char c) {
        whitespace();
        if (pos_ >= text_.size() || text_[pos_] != c)
            throw std::runtime_error(std::string("Invalid JSON: expected '") + c + "'");
        ++pos_;
    }
    std::string parse_string() {
        expect('"');
        std::string result;
        while (pos_ < text_.size()) {
            char c = text_[pos_++];
            if (c == '"') return result;
            if (c != '\\') { result.push_back(c); continue; }
            if (pos_ >= text_.size()) throw std::runtime_error("Invalid JSON escape");
            char escaped = text_[pos_++];
            switch (escaped) {
                case '"': case '\\': case '/': result.push_back(escaped); break;
                case 'b': result.push_back('\b'); break;
                case 'f': result.push_back('\f'); break;
                case 'n': result.push_back('\n'); break;
                case 'r': result.push_back('\r'); break;
                case 't': result.push_back('\t'); break;
                default: throw std::runtime_error("Invalid JSON escape");
            }
        }
        throw std::runtime_error("Unterminated JSON string");
    }
    Json parse_value();

public:
    explicit JsonParser(const std::string& text) : text_(text) {}
    Json parse() {
        whitespace();
        Json result = parse_value();
        whitespace();
        if (pos_ != text_.size()) throw std::runtime_error("Trailing JSON content");
        return result;
    }
};

Json JsonParser::parse_value() {
    whitespace();
    if (pos_ >= text_.size()) throw std::runtime_error("Unexpected end of JSON");
    char c = text_[pos_];
    if (c == '"') return Json{parse_string()};
    if (c == '{') {
        ++pos_; JsonObject object; whitespace();
        if (pos_ < text_.size() && text_[pos_] == '}') { ++pos_; return Json{object}; }
        while (true) {
            std::string key = parse_string();
            expect(':');
            object.emplace(std::move(key), std::make_shared<Json>(parse_value()));
            whitespace();
            if (pos_ >= text_.size()) throw std::runtime_error("Unterminated JSON object");
            if (text_[pos_] == '}') { ++pos_; break; }
            expect(',');
        }
        return Json{object};
    }
    if (c == '[') {
        ++pos_; JsonArray array; whitespace();
        if (pos_ < text_.size() && text_[pos_] == ']') { ++pos_; return Json{array}; }
        while (true) {
            array.push_back(std::make_shared<Json>(parse_value()));
            whitespace();
            if (pos_ >= text_.size()) throw std::runtime_error("Unterminated JSON array");
            if (text_[pos_] == ']') { ++pos_; break; }
            expect(',');
        }
        return Json{array};
    }
    if (text_.compare(pos_, 4, "true") == 0) { pos_ += 4; return Json{true}; }
    if (text_.compare(pos_, 5, "false") == 0) { pos_ += 5; return Json{false}; }
    if (text_.compare(pos_, 4, "null") == 0) { pos_ += 4; return Json{nullptr}; }
    size_t start = pos_;
    if (text_[pos_] == '-' || text_[pos_] == '+') ++pos_;
    bool digits = false;
    while (pos_ < text_.size()) {
        c = text_[pos_];
        if (std::isdigit(static_cast<unsigned char>(c))) { digits = true; ++pos_; continue; }
        if (c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-') { ++pos_; continue; }
        break;
    }
    if (!digits) throw std::runtime_error("Invalid JSON number");
    try {
        double value = std::stod(text_.substr(start, pos_ - start));
        if (!std::isfinite(value)) throw std::runtime_error("Non-finite JSON number");
        return Json{value};
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid JSON number");
    }
}

const JsonObject& as_object(const Json& json, const std::string& field) {
    if (!std::holds_alternative<JsonObject>(json.value))
        throw std::runtime_error("JSON field '" + field + "' must be an object");
    return std::get<JsonObject>(json.value);
}
const JsonArray& as_array(const Json& json, const std::string& field) {
    if (!std::holds_alternative<JsonArray>(json.value))
        throw std::runtime_error("JSON field '" + field + "' must be an array");
    return std::get<JsonArray>(json.value);
}
double required_number(const JsonObject& object, const std::string& field) {
    auto it = object.find(field);
    if (it == object.end()) throw std::runtime_error("Missing JSON field: " + field);
    if (!std::holds_alternative<double>(it->second->value))
        throw std::runtime_error("JSON field '" + field + "' must be a number");
    double value = std::get<double>(it->second->value);
    if (!std::isfinite(value)) throw std::runtime_error("JSON field '" + field + "' must be finite");
    return value;
}
std::string required_string(const JsonObject& object, const std::string& field) {
    auto it = object.find(field);
    if (it == object.end()) throw std::runtime_error("Missing JSON field: " + field);
    if (!std::holds_alternative<std::string>(it->second->value))
        throw std::runtime_error("JSON field '" + field + "' must be a string");
    return std::get<std::string>(it->second->value);
}
}

Scenario load_scenario(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open scenario: " + path);
    std::stringstream buffer;
    buffer << input.rdbuf();
    Json root = JsonParser(buffer.str()).parse();
    const JsonObject& root_object = as_object(root, "root");

    Scenario scenario;
    scenario.frequency_mhz = required_number(root_object, "frequency_mhz");
    scenario.noise_figure_db = required_number(root_object, "noise_figure_db");
    scenario.bandwidth_hz = required_number(root_object, "bandwidth_hz");
    scenario.propagation_model = required_string(root_object, "propagation_model");
    if (scenario.frequency_mhz <= 0 || scenario.bandwidth_hz <= 0)
        throw std::runtime_error("frequency_mhz and bandwidth_hz must be positive");

    auto grid_it = root_object.find("grid");
    if (grid_it == root_object.end()) throw std::runtime_error("Missing JSON field: grid");
    const JsonObject& grid_object = as_object(*grid_it->second, "grid");
    scenario.grid = {
        required_number(grid_object, "min_lat"), required_number(grid_object, "max_lat"),
        required_number(grid_object, "min_lon"), required_number(grid_object, "max_lon"),
        required_number(grid_object, "elevation_m"),
        static_cast<int>(required_number(grid_object, "rows")),
        static_cast<int>(required_number(grid_object, "cols"))};
    if (scenario.grid.rows < 2 || scenario.grid.cols < 2)
        throw std::runtime_error("Grid rows and cols must be at least 2");
    if (scenario.grid.max_lat <= scenario.grid.min_lat ||
        scenario.grid.max_lon <= scenario.grid.min_lon)
        throw std::runtime_error("Invalid grid bounds");

    auto stations_it = root_object.find("stations");
    if (stations_it == root_object.end()) throw std::runtime_error("Missing JSON field: stations");
    for (const std::shared_ptr<Json>& station_json : as_array(*stations_it->second, "stations")) {
        const JsonObject& station_object = as_object(*station_json, "station");
        Station station;
        station.id = required_string(station_object, "id");
        station.lat = required_number(station_object, "lat");
        station.lon = required_number(station_object, "lon");
        station.height_m = required_number(station_object, "height_m");
        station.eirp_dbm = required_number(station_object, "eirp_dbm");
        station.azimuth_deg = required_number(station_object, "azimuth_deg");
        station.beamwidth_deg = required_number(station_object, "beamwidth_deg");
        station.downtilt_deg = required_number(station_object, "downtilt_deg");
        if (station.height_m <= 0 || station.beamwidth_deg <= 0)
            throw std::runtime_error("Station height_m and beamwidth_deg must be positive");
        scenario.stations.push_back(station);
    }
    if (scenario.stations.empty()) throw std::runtime_error("Scenario has no stations");
    return scenario;
}

void write_coverage(const Scenario& scenario, const std::string& dir) {
    std::filesystem::create_directories(dir);
    std::ofstream output(dir + "/coverage.csv");
    if (!output) throw std::runtime_error("Cannot create coverage.csv");
    output << "latitude,longitude,elevation_m,rsrp_dbm,best_server,sinr_db\n";
    output << std::fixed << std::setprecision(6);
    const double noise =
        std::pow(10.0, (-174.0 + 10.0 * std::log10(scenario.bandwidth_hz) +
                         scenario.noise_figure_db) / 10.0);

    for (int row = 0; row < scenario.grid.rows; ++row) {
        for (int column = 0; column < scenario.grid.cols; ++column) {
            Point point{
                scenario.grid.min_lat + (scenario.grid.max_lat - scenario.grid.min_lat) *
                    row / std::max(1, scenario.grid.rows - 1),
                scenario.grid.min_lon + (scenario.grid.max_lon - scenario.grid.min_lon) *
                    column / std::max(1, scenario.grid.cols - 1),
                scenario.grid.elevation_m};
            std::vector<double> powers;
            powers.reserve(scenario.stations.size());
            for (const Station& station : scenario.stations)
                powers.push_back(received_power_dbm(station, point, scenario));

            int best = static_cast<int>(
                std::distance(powers.begin(), std::max_element(powers.begin(), powers.end())));
            double signal = std::pow(10.0, powers[best] / 10.0);
            double interference = 0.0;
            for (size_t i = 0; i < powers.size(); ++i)
                if (static_cast<int>(i) != best)
                    interference += std::pow(10.0, powers[i] / 10.0);
            double sinr_db = 10.0 * std::log10(signal / (interference + noise));
            output << point.lat << ',' << point.lon << ',' << point.elevation_m << ','
                   << powers[best] << ',' << scenario.stations[best].id << ','
                   << sinr_db << '\n';
        }
    }
    if (!output) throw std::runtime_error("Error while writing coverage.csv");
}
}
