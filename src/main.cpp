#include <cmath>
#include <iostream>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Shader.h"
#include "Camera.h"
#include "Entity.h"

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

#include <cmath>


const int WIN_WIDTH = 800, WIN_HEIGHT = 600;
const float FOV = 45.0;

// --- camera state -----------------------------------------------------------

Camera cam = Camera(FOV, WIN_WIDTH, WIN_HEIGHT);

std::vector<float> generateCircle(float cx, float cy, float radius, int segments);

// the functions needed (defined at bottom of file)
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
static void glfwErrorCallback(int code, const char* desc);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void mouse_callback(GLFWwindow* window, double xoffset, double yoffset);
void calcObjectCollisions (Entity& object1, Entity& object2);

struct Boundary {
    std::vector<float> verts;
    std::vector<unsigned int> indices;
    float size;
};

std::vector<float> generateBoundaryVerts(float boundarySize, Boundary& boundary);
void processCollision(Entity& e, Boundary boundary);

int main() {

    glfwSetErrorCallback(glfwErrorCallback);
    // initializing glfw
    glfwInit();
    // setting the versions
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    // need this for all operating systems
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // if on mac, use this preprocessing method for mac os compatibility.
    #ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    // allows identification of the window ID when using something like wayland 
    // I had to do this for my linux distro to allow the tiling window manager to set the window size
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "grav-proj");

    GLFWwindow* window = glfwCreateWindow(WIN_WIDTH, WIN_HEIGHT, "Window", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;

    }


    glfwSetWindowUserPointer(window, &cam);

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);



    // hide + lock the cursor so the trackpad drives the look direction
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);



    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }


    glEnable(GL_DEPTH_TEST);


    // Loading the shader files

    // Mac dir tree path
    Shader ourShader("shaders/vertexShader.vert",
                     "shaders/fragmentShader.frag");

    Boundary cube;
    cube.verts = generateBoundaryVerts(15.0f, cube);

    cube.indices = {
        0, 1,
        1, 2,
        2, 3,
        3, 0,
        4, 5,
        5, 6,
        6, 7,
        7, 4,
        0, 4, 
        1, 5,
        2, 6, 
        3, 7,
    };

    const unsigned int segments = 64;
    // unit circle at the origin -- move/scale it with the model matrix

    std::vector<unsigned int> sphereIndices;

    int stacks   = segments / 2;     // rings pole-to-pole
    int sectors  = segments;         // points around each ring
    int stride   = segments + 1;     // points PER ring (the closing-duplicate column)

    for (int i = 0; i < stacks; ++i) {          // note: < , stop one short
        for (int j = 0; j < sectors; ++j) {     // each patch reaches to i+1, j+1

            unsigned int topLeft     = i * stride + j;
            unsigned int topRight    = i * stride + (j + 1);
            unsigned int bottomLeft  = (i + 1) * stride + j;
            unsigned int bottomRight = (i + 1) * stride + (j + 1);

            // triangle 1
            sphereIndices.push_back(topLeft);
            sphereIndices.push_back(bottomLeft);
            sphereIndices.push_back(topRight);

            // triangle 2
            sphereIndices.push_back(topRight);
            sphereIndices.push_back(bottomLeft);
            sphereIndices.push_back(bottomRight);
        }
    }


    // vertex buffer and array objects
    Entity sphere, sphere2, sphere3, sphere4, sphere5, sphere6, sphere7, sphere8, mesh, boundary;
    std::vector<Entity*> bodies = {&sphere, &sphere2, &sphere3, &sphere4, &sphere5, &sphere6, &sphere7, &sphere8};
    std::vector<Entity*> entities = {&sphere, &sphere2, &sphere3, &mesh, &boundary};

    std::vector<float> sphereVerts = sphere.generateSphere(std::vector<float> {10.0f, 0.0f, 0.0f},
            0.2f, segments, 20.0f);
    std::vector<float> sphereVerts2 = sphere2.generateSphere(std::vector<float> {-10.0f, 0.0f, 0.0f},
            1.0f, segments, 100.0f);
    std::vector<float> sphereVerts3 = sphere3.generateSphere(std::vector<float> {4.0f, 5.0f, 3.0f},
            0.3f, segments, 30.0f);
    std::vector<float> sphereVerts4 = sphere4.generateSphere(std::vector<float> {8.0f, 6.0f, 7.0f},
            0.2f, segments, 20.0f);
    std::vector<float> sphereVerts5 = sphere5.generateSphere(std::vector<float> {9.0f, -1.0f, 9.0f},
            0.5f, segments, 50.0f);
    std::vector<float> sphereVerts6 = sphere6.generateSphere(std::vector<float> {6.0f, -4.0f, 7.0f},
            0.26f, segments, 26.0f);
    std::vector<float> sphereVerts7 = sphere7.generateSphere(std::vector<float> {8.0f, 8.0f, 6.0f},
            0.8f, segments, 8.0f);
    std::vector<float> sphereVerts8 = sphere8.generateSphere(std::vector<float> {12.0f, 7.0f, 8.0f},
            0.1f, segments, 1.0f);
    std::vector<float> meshVerts = mesh.makeGrid(20.0f, 5.0f);

    // generate the buffer objects
    sphere.genBufferObject(sphereVerts, GL_STATIC_DRAW, true, sphereIndices); //    | these 3 take in a EBO 
    sphere2.genBufferObject(sphereVerts2, GL_STATIC_DRAW, true, sphereIndices); //  | so the check is set to true
    sphere3.genBufferObject(sphereVerts3, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
    sphere4.genBufferObject(sphereVerts4, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
    sphere5.genBufferObject(sphereVerts5, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
    sphere6.genBufferObject(sphereVerts6, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
    sphere7.genBufferObject(sphereVerts7, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
    sphere8.genBufferObject(sphereVerts8, GL_STATIC_DRAW, true, sphereIndices); //  | and I pass in indices vertex
                                                                                

    // generate the boundary for the objects to bounce off 
    boundary.genBufferObject(cube.verts, GL_STATIC_DRAW, true, cube.indices);
                                                                                
    // Below doesn't need an EBO so I don't pass in indice vertex or and EBO check bool (they both default to nothing.)
    mesh.genBufferObject(meshVerts, GL_STATIC_DRAW);

    // model for the attractor spheres
    // I want them to be small to create a reference point of attraction for the object bring effected
    sphere.model = glm::translate(sphere.model, glm::make_vec3(sphere.position.data()));
    sphere.setMass(30.0f);
    sphere.setVelocity(28.0f, 3.0f, 10.0f);

    sphere2.setVelocity(-10.0f, 7.50f, 8.40f);

    sphere3.model = glm::translate(sphere3.model, glm::make_vec3(sphere3.position.data()));

    sphere4.model = glm::translate(sphere4.model, glm::make_vec3(sphere4.position.data()));

    sphere5.model = glm::translate(sphere5.model, glm::make_vec3(sphere5.position.data()));

    sphere6.model = glm::translate(sphere6.model, glm::make_vec3(sphere6.position.data()));

    sphere7.model = glm::translate(sphere7.model, glm::make_vec3(sphere7.position.data()));

    sphere8.model = glm::translate(sphere8.model, glm::make_vec3(sphere8.position.data()));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    // the actual window process
    while (!glfwWindowShouldClose(window)) {

        float currentFrame = (float)glfwGetTime();
        float lastPrint = 0;
        cam.deltaTime = currentFrame - cam.lastFrame;
        cam.lastFrame = currentFrame;

        cam.processInput(window);

        glClearColor(.2f, .3f, .3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ourShader.use();

        glm::mat4 view = glm::lookAt(cam.cameraPos, cam.cameraPos + cam.cameraFront, cam.cameraUp);

        glm::mat4 projection = glm::perspective(glm::radians(cam.fov),
                                                (float)WIN_WIDTH / (float)WIN_HEIGHT,
                                                0.1f, 100.0f);
        glm::mat4 model = glm::mat4(1.0f);
        

        ourShader.setMat4("model", model);
        ourShader.setMat4("view", view);
        ourShader.setMat4("projection", projection);


        // Calculate Graivty and position of each entity present on the field
        for (auto i = bodies.begin(); i < bodies.end(); ++i){
            Entity* object = *i;
            glm::vec3 totAccel = glm::vec3(0.0f);
            for(auto j = bodies.begin(); j < bodies.end(); ++j){
                if (j == i) continue;
                Entity* attract = *j;
                totAccel += object->calcAccelDueToGrav(glm::make_vec3(attract->position.data()),
                        glm::make_vec3(object->position.data()), attract->mass);
            }
            for (auto j = bodies.end() - 1; j > i; --j){
                calcObjectCollisions(**j, *object);
            }
            object->calcPosFromAccel(totAccel, cam.deltaTime);
            object->model = glm::translate(glm::mat4(1.0f), glm::make_vec3(object->position.data()));

            ourShader.setMat4("model", object->model);
            processCollision(*object, cube);
            glBindVertexArray(object->VAO);
            glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);
        }

        ourShader.setVec4("color", glm::vec4(1.0f, 0.5f, 0.0f, 1.0f));
        
        ourShader.setMat4("model", glm::mat4(1.0f));
        glBindVertexArray(mesh.VAO);
        glDrawArrays(GL_LINES, 0, meshVerts.size() / 3);

        glBindVertexArray(boundary.VAO);
        glDrawElements(GL_LINES, (GLsizei)cube.indices.size(), GL_UNSIGNED_INT, 0);

        ImGui::Begin("WINDOW TIME");
        ImGui::Text("Hi there floating balls of energy and mass!");
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // delete the buffers and arrays from memory for each entity being generated
    // because I hard coded the boundary vertex and element objects, they are separate
    for (auto e : entities){
        glDeleteVertexArrays(1, &e->VAO);
        glDeleteBuffers(1, &e->VBO);
        if (e->EBO != NAN) glDeleteBuffers(1, &e->EBO);
    }

    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// This generates a circle around a center point using TRIANGLES_FAN
// later in the glDrawArrays function
//std::vector<float> generateCircle(float cx, float cy, float radius, int segments) {
//    std::vector<float> verts;
//    verts.reserve((segments + 2) * 3);
//
//    verts.push_back(cx);
//    verts.push_back(cy);
//    verts.push_back(0.0f);
//
//    for (int i = 0; i <= segments; ++i) {
//        float angle = 2.0f * (float)M_PI * i / segments;
//        verts.push_back(cx + radius * cosf(angle));
//        verts.push_back(cy + radius * sinf(angle));
//        verts.push_back(0.0f);
//    }
//
//    return verts;
//}


// if an error, pass out the arg
static void glfwErrorCallback(int code, const char* desc) {
    std::cerr << "GLFW error " << code << ": " << desc << std::endl;
}

// reference the object via pointer passing in the window so that the c code
// doesn't realize it's a class object
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    Camera* cam = (Camera*)glfwGetWindowUserPointer(window);
    cam->processScroll((float)xoffset, (float)yoffset);
}

// same here
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    Camera* cam = (Camera*)glfwGetWindowUserPointer(window);
    cam->processMouse((float)xpos, (float)ypos);
}

// Set the size of the boundary and then use that float to set the boundary vertices and pass it back
std::vector<float> generateBoundaryVerts (float boundarySize, Boundary& boundary){
    boundary.size = boundarySize;

    return std::vector<float> {
        boundarySize, boundarySize, boundarySize,
        boundarySize, -boundarySize, boundarySize,
        -boundarySize, -boundarySize, boundarySize,
        -boundarySize, boundarySize, boundarySize,

        boundarySize, boundarySize, -boundarySize,
        boundarySize, -boundarySize, -boundarySize,
        -boundarySize, -boundarySize, -boundarySize,
        -boundarySize, boundarySize, -boundarySize,
    };
}

void processCollision(Entity& e, Boundary boundary){
    float restForce = 0.85f;
    // iterate through each axis
    for (int i = 0; i < 3; ++i){
        if ( (e.position[i] + e.radius) >= boundary.size && e.velocity[i] > 0){
            e.velocity[i] = restForce * -e.velocity[i];
        }
        else if ( (e.position[i] - e.radius) <= -boundary.size && e.velocity[i] < 0){
            e.velocity[i] = restForce * -e.velocity[i];
        }else std::cout << "false" << std::endl;
    }
}

void calcObjectCollisions (Entity& object1, Entity& object2){

    float restCoefficient = 0.85;
    // get local reference to position vector
    float& aX = object1.position[0], &aY = object1.position[1], &aZ = object1.position[2],
        &bX = object2.position[0], &bY = object2.position[1], &bZ = object2.position[2];

    // get difference of each axis distance
    auto deltaX = bX - aX, deltaY = bY - aY, deltaZ = bZ - aZ;

    // euclidean distance between the two objects
    auto distance = std::sqrt((deltaX * deltaX) + (deltaY * deltaY) + (deltaZ * deltaZ));

    auto overlap = object1.radius + object2.radius - distance;

    // collision check. If distance of two objects is <= sum of radius', they are colliding 
    if  (overlap > 0){
        // calculate the normal
        glm::vec3 norm;
        if (distance == 0){
            norm = {1.0f, 0.0f, 0.0f};
        }else norm = {deltaX / distance, deltaY / distance, deltaZ / distance};

        float vRel = glm::dot((object1.velocity - object2.velocity), norm);
        if (vRel > 0.0f){
            auto impulse = ((1 + restCoefficient) * vRel) / ( (1 / object1.mass) + (1 / object2.mass));

            object1.velocity = object1.velocity - (impulse / object1.mass) * norm;
            object2.velocity = object2.velocity + (impulse / object2.mass) * norm;
        }

        // change the position of the objects so they don't jitter between eachother in edge cases
        glm::vec3 pos1 = glm::make_vec3(object1.position.data()) - norm * overlap * (1 / object1.mass)/(1 / object1.mass + 1 / object2.mass);
        glm::vec3 pos2 = glm::make_vec3(object2.position.data()) + norm * overlap * (1 / object2.mass)/(1 / object1.mass + 1 / object2.mass);

        object1.position[0] = pos1.x;
        object2.position[0] = pos2.x;

        object1.position[1] = pos1.y;
        object2.position[1] = pos2.y;

        object1.position[2] = pos1.z;
        object2.position[2] = pos2.z;
    }
}
