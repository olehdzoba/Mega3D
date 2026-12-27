
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <numbers>
#include <iomanip>
#include <sstream>
#include <vector>

struct Vec4 {
    float x, y, z, w;

    float& operator[](int i) {
        return (&x)[i];
    }

    const float& operator[](int i) const {
        return (&x)[i];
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

// Window dimensions
constexpr int WIDTH = 800;
constexpr int HEIGHT = 600;

// Three vertices in window coordinates
Vec4 A_final = { 301.2f, 214.2f, 0.7935f, 1.0f };
Vec4 B_final = { 477.0f, 233.0f, 0.8640f, 1.0f };
Vec4 C_final = { 400.0f, 375.0f, 0.8335f, 1.0f };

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

    // 1. Geometry: Define object in local coordinates
    Vec4 A_h = { -1, -1, 0, 1 };
    Vec4 B_h = { 1, -1, 0, 1 };
    Vec4 C_h = { 0, 1, 0, 1 };

    // 2. Model transform: Transform object into world coordinates
    auto T = createTranslationMatrix(Vec4{ 0, 0, -4, 1 });
    auto R = createRotationYMatrix(std::numbers::pi / 6); 

    auto M_model = T * R; 

    auto A_world = M_model * A_h; 
    auto B_world = M_model * B_h;
    auto C_world = M_model * C_h; 

    std::cout << "After applying M_model: \n"; 
    std::cout << A_world.toString() << "\n";
    std::cout << B_world.toString() << "\n";
    std::cout << C_world.toString() << "\n";

    // 3. View transform: Transform object into camera's perspective 
    // Q: (camera's perspective? what does the next step do then? does this step just reorients the world so that the camera is at the origin?) 
    // TODO: add proper view transform
    auto A_eye = A_world; 
    auto B_eye = B_world; 
    auto C_eye = C_world; 

    // 4.  Projection transform: Project the world into a cubic frustum space 
    auto M_proj = createProjectionMatrix(std::numbers::pi / 2, 1, 1, 10);

    auto A_clip = M_proj * A_eye; 
    auto B_clip = M_proj * B_eye; 
    auto C_clip = M_proj * C_eye; 

    std::cout << "\nAfter applying M_proj: \n";
    std::cout << A_clip.toString() << "\n";
    std::cout << B_clip.toString() << "\n";
    std::cout << C_clip.toString() << "\n";

    // 5. Clipping: Keep only objects within frustum, add vertices when needed
    std::vector<Vec4> points = { A_clip, B_clip, C_clip }; 
    points = applyClipping(points);

    std::cout << "\nSuccessfully applied clipping.\n";

    // 6. Perspective division: Normalize the coordinates to NDC (ie. farther objects appear smaller < really?)
    // Q: ^^^
    points = applyPerspectiveDivision(points); 

    auto A_ndc = points[0];
    auto B_ndc = points[1]; 
    auto C_ndc = points[2];

    std::cout << "\nAfter applying perspective division (NDC): \n";
    std::cout << A_ndc.toString() << "\n";
    std::cout << B_ndc.toString() << "\n";
    std::cout << C_ndc.toString() << "\n";

    // 7. Viewport transformation: Project 3D onto 2D image plane scaled to window size (< is it really scaled? i guess so)
    // Q: ^^^

    auto M_viewport = createViewportTransformMatrix(WIDTH, HEIGHT); 

    auto A_win = M_viewport * A_ndc; 
    auto B_win = M_viewport * B_ndc; 
    auto C_win = M_viewport * C_ndc; 

    std::cout << "\nAfter applying M_viewport: \n";
    std::cout << A_win.toString() << "\n";
    std::cout << B_win.toString() << "\n";
    std::cout << C_win.toString() << "\n";

    // 8. Rasterize: Pass viewport points to GPU to render
    // Here technically OpenGL wants NDC coords and performs step 7. internally
    // To accomodate for this "drawVertex" performs the inverse of step 7. to drop it 
    
    // TODO: add lighting
    // TODO: add z-buffer 

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Draw triangle
        glColor3f(0.2f, 0.8f, 0.3f);

        glBegin(GL_TRIANGLES);
        drawVertex(A_win);
        drawVertex(B_win);
        drawVertex(C_win);
        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
