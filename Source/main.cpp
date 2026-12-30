
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <numbers>
#include <iomanip>
#include <sstream>
#include <vector>
#include <array>
#include <algorithm>

struct Vec4 {
    float x, y, z, w;

    Vec4 operator+(const Vec4& other) const {
        return Vec4{
            x + other.x,
            y + other.y,
            z + other.z,
            w
        };
    }

    Vec4 operator-(const Vec4& other) const {
        return Vec4{
            x - other.x,
            y - other.y,
            z - other.z,
            w
        };
    }

    Vec4 operator/(float f) const {
        return Vec4{
            x / f,
            y / f,
            z / f,
            w
        };
    }

    float& operator[](int i) {
        return (&x)[i];
    }

    const float& operator[](int i) const {
        return (&x)[i];
    }

    Vec4 normalize() const {
        float length = std::sqrt(x * x + y * y + z * z);

        if (length == 0.0f)
            return *this;

        return {
            x / length,
            y / length,
            z / length,
            w
        };
    }

    float dot(const Vec4& other) const {
        return x * other.x + y * other.y + z * other.z; 
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);
        oss << "(" << x << ", " << y << ", "
            << z << ", " << w << ")";
        return oss.str();
    }
};

struct Matrix4x4 {
    float m[4][4] = {};

    // Matrix-vector multiplication: M * v
    Vec4 operator*(const Vec4& v) const
    {
        Vec4 result{ 0, 0, 0, 0 };

        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                result[row] += m[row][col] * v[col];
            }
        }

        return result;
    }

    // Matrix-matrix multiplication: M1 * M2
    Matrix4x4 operator*(const Matrix4x4& other) const
    {
        Matrix4x4 result;

        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                for (int k = 0; k < 4; ++k) {
                    result.m[row][col] +=
                        m[row][k] * other.m[k][col];
                }
            }
        }

        return result;
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);

        for (int row = 0; row < 4; ++row) {
            oss << "[ ";

            for (int col = 0; col < 4; ++col) {
                oss << std::setw(9) << m[row][col] << " ";
            }

            oss << "]";

            if (row < 3)
                oss << "\n";
        }

        return oss.str();
    }
};

struct k_RGB {
    float R;
    float G;
    float B;

    k_RGB operator*(const k_RGB& other) const {
        return k_RGB {
            R * other.R,
            G * other.G,
            B * other.B
        };
    }
    k_RGB operator*(float other) const {
        return k_RGB{
            R * other,
            G * other,
            B * other
        };
    }
    k_RGB operator+(const k_RGB& other) const {
        return k_RGB{
            R + other.R,
            G + other.G,
            B + other.B
        };
    }

    k_RGB cap() const {
        return k_RGB{
            R > 1 ? 1 : R,
            G > 1 ? 1 : G,
            B > 1 ? 1 : B,
        };
    }

    std::string toString() const
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3);
        oss << "(" << R << ", " << G << ", " << B << ")";
        return oss.str();
    }
};

Matrix4x4 createTranslationMatrix(const Vec4& translation)
{
    Matrix4x4 T;

    T.m[0][0] = 1.0f;
    T.m[1][1] = 1.0f;
    T.m[2][2] = 1.0f;
    T.m[3][3] = 1.0f;

    T.m[0][3] = translation.x;
    T.m[1][3] = translation.y;
    T.m[2][3] = translation.z;

    return T;
}

Matrix4x4 createRotationXMatrix(const float angleX)
{
    Matrix4x4 R;

    float cos = std::cos(angleX);
    float sin = std::sin(angleX);

    R.m[0][0] = 1.0f;
    R.m[1][1] = cos; 
    R.m[1][2] = -sin;
    R.m[2][1] = sin;
    R.m[2][2] = cos;
    R.m[3][3] = 1.0f; 

    return R; 
}

Matrix4x4 createRotationYMatrix(const float angleY)
{
    Matrix4x4 R;

    float cos = std::cos(angleY);
    float sin = std::sin(angleY);

    R.m[1][1] = 1.0f;
    R.m[0][0] = cos;
    R.m[0][2] = sin;
    R.m[2][0] = -sin;
    R.m[2][2] = cos;
    R.m[3][3] = 1.0f;

    return R;
}

Matrix4x4 createRotationZMatrix(const float angleZ)
{
    Matrix4x4 R;

    float cos = std::cos(angleZ);
    float sin = std::sin(angleZ);

    R.m[2][2] = 1.0f;
    R.m[0][0] = cos;
    R.m[0][1] = -sin;
    R.m[1][0] = sin;
    R.m[1][1] = cos;
    R.m[3][3] = 1.0f;

    return R;
}

Matrix4x4 createProjectionMatrix(
    const float FOV_y, 
    const float aspect, 
    const float nearPlane,
    const float farPlane
) {
    Matrix4x4 M; 

    // Focal length
    float f = 1 / std::tan(FOV_y / 2); 

    M.m[0][0] = f / aspect; 
    M.m[1][1] = f; 
    M.m[2][2] = (nearPlane + farPlane) / (nearPlane - farPlane); 
    M.m[2][3] = 2 * nearPlane * farPlane / (nearPlane - farPlane); 
    M.m[3][2] = -1.0f;
    
    return M; 
}

std::vector<Vec4> applyClipping(const std::vector<Vec4>& points)
{
    // TODO: obviously add correct clipping

    for (auto p : points)
    {
        if (-p.w > p.x || p.x > p.w ||
            -p.w > p.y || p.y > p.w ||
            -p.w > p.z || p.z > p.w) {
            throw std::invalid_argument("points must be within clipping space"); 
        }
    }

    return points; 
}

std::vector<Vec4> applyPerspectiveDivision(const std::vector<Vec4>& points)
{
    std::vector<Vec4> result; 

    for (auto p : points)
    {
        Vec4 v = { p.x / p.w, p.y / p.w, p.z / p.w, 1 }; 
        result.push_back(v); 
    }

    return result;
}

Matrix4x4 createViewportTransformMatrix(int winWidth, int winHeight) {
    Matrix4x4 M; 

    // well yeah, it does look like a scale + translate matrix
    M.m[0][0] = winWidth / 2; 
    M.m[0][3] = winWidth / 2; 
    M.m[1][1] = winHeight / 2; 
    M.m[1][3] = winHeight / 2; 
    M.m[2][2] = 0.5f; 
    M.m[2][3] = 0.5f; 
    M.m[3][3] = 1.0f; 

    return M; 
}



k_RGB rgb2coeffs(float r, float g, float b) {
    if (r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) {
        //throw std::invalid_argument("invalid collor in rgb");
    }

    k_RGB coeffs = {
        r / 255,
        g / 255,
        b / 255
    }; 

    return coeffs; 
}

Vec4 calculateCrossProduct(Vec4 a, Vec4 b) {
    return Vec4 {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
        1
    };
}

std::vector<std::vector<int>> buildVertexAdjacency(const std::vector<int>& indices, int vertexCount) {
    auto adjacency = std::vector<std::vector<int>>(vertexCount);

    for (int i = 0; i < indices.size(); i += 3) {
        int triangleIdx = i / 3; 

        int A_idx = indices[i];
        int B_idx = indices[i + 1];
        int C_idx = indices[i + 2];

        adjacency[A_idx].push_back(triangleIdx);
        adjacency[B_idx].push_back(triangleIdx);
        adjacency[C_idx].push_back(triangleIdx);
    }

    return adjacency; 
}

Vec4 calculateAverageNormal(
    const std::vector<Vec4>& vertices, 
    const std::vector<int>& indices, 
    const std::vector<int>& triangleIndices
) {
    Vec4 sum = { 0, 0, 0, 0 }; 

    for (int tIdx : triangleIndices) {
        int i = tIdx * 3;
        int A_idx = indices[i];
        int B_idx = indices[i + 1];
        int C_idx = indices[i + 2];

        Vec4 A = vertices[A_idx];
        Vec4 B = vertices[B_idx];
        Vec4 C = vertices[C_idx];

        Vec4 vec_N = calculateCrossProduct(B - A, C - A).normalize();
        sum = sum + vec_N;
    }

    return sum.normalize(); 
}

// Window dimensions
constexpr int WIDTH = 800;
constexpr int HEIGHT = 600;

const std::string SHADING_TYPE = "GOURAUD";

// TODO: add view transform to allow moving camera
// TODO: add z-buffer

template<typename T>
std::ostream& operator<<(std::ostream& os, const std::vector<T>& v) {
    os << "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) os << ", ";
        os << v[i];
    }
    os << "]";
    return os;
}

int main()
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    GLFWwindow* window = glfwCreateWindow(
        WIDTH, HEIGHT, "Triangle Rasterization", nullptr, nullptr
    );

    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Set viewport
    glViewport(0, 0, WIDTH, HEIGHT);
    
    // ---

    std::vector<Vec4> vertices = {
        Vec4 { 1, 1, 1, 1 },
        Vec4 { -1, 1, 1, 1 },
        Vec4 { -1, -1, 1, 1 },
        Vec4 { 1, -1, 1, 1 },
        Vec4 { 1, 1, -1, 1 },
        Vec4 { -1, 1, -1, 1 },
        Vec4 { -1, -1, -1, 1 },
        Vec4 { 1, -1, -1, 1 }
    };

    std::vector<int> indices = {
        0, 1, 3,
        1, 2, 3,
        0, 3, 4,
        3, 7, 4,
        0, 4, 1,
        4, 5, 1,
        2, 6, 3,
        3, 6, 7,
        1, 5, 6, 
        1, 6, 2, 
        4, 7, 6, 
        5, 4, 6
    };

    if (indices.size() % 3 != 0) {
        throw std::invalid_argument("indices buffer must be divisible by 3");
    }

    const auto vertexAdjancency = buildVertexAdjacency(indices, vertices.size()); 

    //std::cout << vertexAdjancency << "\n";

    const k_RGB ambientColor = rgb2coeffs(0, 0, 0);
    const k_RGB cubeColor = rgb2coeffs(181, 115, 9);
    const k_RGB ligthIntensity = rgb2coeffs(255, 255, 255);

    std::cout << "Cube color: " << cubeColor.toString() << "\n";

    Vec4 lightSource = { 0, 0, 0, 1 }; 

    auto T = createTranslationMatrix(Vec4{ 0, 0, -4, 1 });
    auto R = createRotationYMatrix(std::numbers::pi / 6); 
    auto M_model = T * R;
    auto M_proj = createProjectionMatrix(std::numbers::pi / 2, 1, 1, 10);
    
    // ---

    std::vector<Vec4> vertices_world = {}; 

    for (auto V_h : vertices) {
        auto V_world = M_model * V_h;
        vertices_world.push_back(V_world); 
    }

    // -. Compute lighting!
    // TODO: add specular
    // TODO: add directional light source
    // TODO: check with multiple light sources
    std::vector<k_RGB> lightingInfo = {}; 

    for (int i = 0; i < indices.size(); i += 3) {
        // Triangle ABC, A_idx, B_idx, C_idx are references to A,B,C in vertices array
        int A_idx = indices[i];
        int B_idx = indices[i + 1];
        int C_idx = indices[i + 2];

        std::cout << A_idx << ":" << B_idx << ":" << C_idx << "\n";

        auto A = vertices_world[A_idx];
        auto B = vertices_world[B_idx];
        auto C = vertices_world[C_idx];
        
        if (SHADING_TYPE == "FLAT") {
            auto centroid = (A + B + C) / 3; 

            auto vec_N = calculateCrossProduct(B - A, C - A).normalize();
            auto vec_L = (lightSource - centroid).normalize();
            
            float f = std::max(0.0f, vec_N.dot(vec_L));

            k_RGB color = ambientColor + cubeColor * ligthIntensity * f;
            color = color.cap();

            lightingInfo.push_back(color);
        }
        else if (SHADING_TYPE == "GOURAUD") {
            std::vector<int> adjacentTriangles_A = vertexAdjancency[A_idx];
            std::vector<int> adjacentTriangles_B = vertexAdjancency[B_idx];
            std::vector<int> adjacentTriangles_C = vertexAdjancency[C_idx];

            auto vec_N_A = calculateAverageNormal(vertices_world, indices, adjacentTriangles_A);
            auto vec_N_B = calculateAverageNormal(vertices_world, indices, adjacentTriangles_B);
            auto vec_N_C = calculateAverageNormal(vertices_world, indices, adjacentTriangles_C);

            auto vec_L_A = (lightSource - A).normalize();
            auto vec_L_B = (lightSource - B).normalize();
            auto vec_L_C = (lightSource - C).normalize();

            float fA = std::max(0.0f, vec_N_A.dot(vec_L_A));
            float fB = std::max(0.0f, vec_N_B.dot(vec_L_B));
            float fC = std::max(0.0f, vec_N_C.dot(vec_L_C));
            
            k_RGB colorA = ambientColor + cubeColor * ligthIntensity * fA;
            k_RGB colorB = ambientColor + cubeColor * ligthIntensity * fB;
            k_RGB colorC = ambientColor + cubeColor * ligthIntensity * fC;
            colorA = colorA.cap();
            colorB = colorB.cap();
            colorC = colorC.cap();

            lightingInfo.push_back(colorA);
            lightingInfo.push_back(colorB);
            lightingInfo.push_back(colorC);

            if (A_idx == 0) {
                std::cout << "fA: " << fA << "\n"; 
                std::cout << "A_idx = 0 : " << colorA.toString() << "\n"; 
            }
         
            //std::cout << colorA.toString() << ":" << colorB.toString() << ":" << colorC.toString() << "\n";
        }
        else {
            throw std::invalid_argument("unsupported shading type"); 
        }
    }

    std::vector<Vec4> vertices_clip = {};

    for (auto V_world : vertices_world) {
        auto V_clip = M_proj * V_world;
        vertices_clip.push_back(V_clip);
    }

    // TODO: clipping just assumes that the object is inside frustum and panics otherwise
    vertices_clip = applyClipping(vertices_clip);
    std::vector<Vec4> vertices_ndc = applyPerspectiveDivision(vertices_clip);

    // --- 

    std::cout << "#colors:" << lightingInfo.size() << "\n";

    bool once = false; 

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        for (int i = 0; i < indices.size(); i += 3) {
            int A_idx = indices[i]; 
            int B_idx = indices[i + 1];
            int C_idx = indices[i + 2]; 

            if (!once) {
                std::cout << A_idx << ":" << B_idx << ":" << C_idx << "\n"; 
            }
            
            auto A_ndc = vertices_ndc[A_idx];
            auto B_ndc= vertices_ndc[B_idx];
            auto C_ndc = vertices_ndc[C_idx];

            if (SHADING_TYPE == "FLAT") {
                auto c = lightingInfo[i / 3];

                glColor3f(c.R, c.G, c.B);
                glBegin(GL_TRIANGLES);
                glVertex3f(A_ndc.x, A_ndc.y, A_ndc.z);
                glVertex3f(B_ndc.x, B_ndc.y, B_ndc.z);
                glVertex3f(C_ndc.x, C_ndc.y, C_ndc.z);
                glEnd();
            }
            else if (SHADING_TYPE == "GOURAUD") {
                auto cA = lightingInfo[i];
                auto cB = lightingInfo[i + 1];
                auto cC = lightingInfo[i + 2];

                if (!once) {
                    //std::cout << cA.toString() << ":" << cB.toString() << ":" << cC.toString() << "\n";
                }

                glBegin(GL_TRIANGLES);
                glColor3f(cA.R, cA.G, cA.B);
                glVertex3f(A_ndc.x, A_ndc.y, A_ndc.z);
                glColor3f(cB.R, cB.G, cB.B);
                glVertex3f(B_ndc.x, B_ndc.y, B_ndc.z);
                glColor3f(cC.R, cC.G, cC.B);
                glVertex3f(C_ndc.x, C_ndc.y, C_ndc.z);
                glEnd();
            }
            else {
                throw std::invalid_argument("unsupported shading type");
            }
        }

        once = true;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
