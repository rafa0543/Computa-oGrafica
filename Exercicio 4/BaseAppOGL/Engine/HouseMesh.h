#pragma once
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <locale>
#include <utility>

// Cada vertice do arquivo possui uma posicao XYZ e uma coordenada UV.
struct HouseVertex { float x, y, z, u, v; };
struct HouseTriangle {
    HouseVertex vertices[3];
    float nx, ny, nz;
};

class HouseMesh {
public:
    std::vector<HouseTriangle> triangles;

    bool load(const std::string& path, std::string& error) {
        std::ifstream file(path);
        if (!file) { error = "Cannot open " + path; return false; }
        std::vector<float> values;
        std::string line;
        size_t lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            for (char& c : line) if (c == ',') c = ' ';
            std::istringstream row(line);
            row.imbue(std::locale::classic());
            while (row >> std::ws && !row.eof()) {
                float value;
                if (!(row >> value) || !std::isfinite(value)) {
                    error = "Invalid number on line " + std::to_string(lineNumber);
                    return false;
                }
                values.push_back(value);
            }
        }
        if (file.bad() || values.empty() || values.size() % 15 != 0) {
            error = "Incomplete or empty triangle data";
            return false;
        }
        std::vector<HouseTriangle> result;
        result.reserve(values.size() / 15);
        for (size_t i = 0; i < values.size(); i += 15) {
            HouseTriangle triangle{};
            for (size_t k = 0; k < 3; ++k) {
                const size_t j = i + k * 5;
                triangle.vertices[k] = {values[j], values[j+1], values[j+2], values[j+3], values[j+4]};
            }
            // Produto vetorial dos dois lados: normal perpendicular a face.
            const auto& a = triangle.vertices[0];
            const auto& b = triangle.vertices[1];
            const auto& c = triangle.vertices[2];
            const double ux = double(b.x)-a.x, uy = double(b.y)-a.y, uz = double(b.z)-a.z;
            const double vx = double(c.x)-a.x, vy = double(c.y)-a.y, vz = double(c.z)-a.z;
            const double nx = uy*vz-uz*vy, ny = uz*vx-ux*vz, nz = ux*vy-uy*vx;
            const double length = std::sqrt(nx*nx+ny*ny+nz*nz);
            if (length < 1e-10 || !std::isfinite(length)) {
                error = "Degenerate triangle " + std::to_string(i/15 + 1);
                return false;
            }
            triangle.nx = float(nx/length); triangle.ny = float(ny/length); triangle.nz = float(nz/length);
            result.push_back(triangle);
        }
        // Substitui o modelo apenas depois de validar todos os dados.
        triangles = std::move(result);
        error.clear();
        return true;
    }
};
