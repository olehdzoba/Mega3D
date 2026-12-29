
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
        throw std::invalid_argument("invalid collor in rgb");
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

// Window dimensions
constexpr int WIDTH = 800;
constexpr int HEIGHT = 600;

// TODO: add view transform to allow moving camera
// TODO: add z-buffer
    
// Convert window coordinates back to NDC
void drawVertex(const Vec4& p)
{
    float x_ndc = 2.0f * p.x / WIDTH - 1.0f;
    float y_ndc = 2.0f * p.y / HEIGHT - 1.0f;
    float z_ndc = 2.0f * p.z - 1.0f;

    glVertex3f(x_ndc, y_ndc, z_ndc);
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


    const k_RGB ambientColor = rgb2coeffs(0, 0, 0);
    const k_RGB cubeColor = rgb2coeffs(181, 115, 9);
    const k_RGB ligthIntensity = rgb2coeffs(255, 255, 255);

    std::cout << cubeColor.toString() << "\n"; 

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
    std::vector<k_RGB> lightingInfo = {}; 

    for (int i = 0; i < indices.size(); i += 3) {
        auto A = vertices_world[indices[i]];
        auto B = vertices_world[indices[i + 1]];
        auto C = vertices_world[indices[i + 2]];
        auto centroid = (A + B + C) / 3; 

        auto vec_N = calculateCrossProduct(B - A, C - A).normalize(); 
        auto vec_L = (lightSource - centroid).normalize(); 

        float f = std::max(0.0f, vec_N.dot(vec_L)); 

        k_RGB color = ambientColor + cubeColor * ligthIntensity * f;
        color = color.cap(); 

        lightingInfo.push_back(color); 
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

    std::cout << "Colors:" << lightingInfo.size() << "\n";

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        for (int i = 0; i < indices.size(); i += 3) {
            int colorIdx = i / 3; 
            
            auto C = lightingInfo[colorIdx]; 

            auto A_ndc = vertices_ndc[indices[i]];
            auto B_ndc= vertices_ndc[indices[i + 1]];
            auto C_ndc = vertices_ndc[indices[i + 2]];

            // Draw triangle
            glColor3f(C.R, C.G, C.B);
            glBegin(GL_TRIANGLES);
            glVertex3f(A_ndc.x, A_ndc.y, A_ndc.z);
            glVertex3f(B_ndc.x, B_ndc.y, B_ndc.z);
            glVertex3f(C_ndc.x, C_ndc.y, C_ndc.z);
            glEnd();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
