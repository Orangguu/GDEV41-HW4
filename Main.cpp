#include "raylib.h"
#include <raymath.h>
#include <vector>
#include <cmath>
#include <iostream>
using namespace std;

const int CELL_SIZE = 80;
const int SPEED = 150;
const int WINDOW_HEIGHT = 720;
const int WINDOW_WIDTH = 1280;
const int elasticity_coefficient = 1;
const int FPS = 60;
const float TIMESTEP = 1.0f / FPS;


struct Circle{
    Vector2 position;
    float radius;
    float mass;
    float inverse_mass;
    Vector2 velocity;
    Color color;
};

struct GridCell {
    vector<Circle*> array_of_circles;
};


void DrawCell(GridCell cell, int column, int row){
    DrawRectangle(column * CELL_SIZE, row * CELL_SIZE, CELL_SIZE, CELL_SIZE, WHITE);
    DrawText(TextFormat("%d", cell.array_of_circles.size()), column * CELL_SIZE,  row * CELL_SIZE, 20, BLACK);
    DrawText(TextFormat("%d, %d", column, row), column * CELL_SIZE + (CELL_SIZE - 40),  row * CELL_SIZE + (CELL_SIZE - 20), 16, GRAY);
    DrawRectangleLines(column * CELL_SIZE, row * CELL_SIZE, CELL_SIZE, CELL_SIZE, BLACK);
}

Vector2 getMinCircleCoords(Circle *entity){
    return Vector2 {floorf((entity->position.x - entity->radius)/CELL_SIZE), floorf((entity->position.y - entity->radius)/CELL_SIZE)};
}

Vector2 getMaxCircleCoords(Circle *entity){
    return Vector2 {floorf((entity->position.x + entity->radius)/CELL_SIZE), floorf((entity->position.y + entity->radius)/CELL_SIZE)};
}

void applyWallCollision(Circle *entity){
    if(entity->position.x + entity->radius >= WINDOW_WIDTH) {
        entity->position.x = WINDOW_WIDTH - entity->radius;
        entity->velocity.x *= -1;
    }    

    if(entity->position.x - entity->radius <= 0){
        entity->position.x = entity->radius;
        entity->velocity.x *= -1;
    }
    if(entity->position.y + entity->radius >= WINDOW_HEIGHT) {
        entity->position.y = WINDOW_HEIGHT - entity->radius;
        entity->velocity.y *= -1;
    }

    if(entity->position.y - entity->radius <= 0){
        entity->position.y = entity->radius;
        entity->velocity.y *= -1;
    }
}

Circle* makeRandomCircle(Vector2 mouse_pos, bool isBigCircle){
    Color random_color = { (unsigned char)GetRandomValue(0, 255), (unsigned char)GetRandomValue(0, 255), (unsigned char)GetRandomValue(0, 255), 255 };
    Circle* new_circle = new Circle();
     if(!isBigCircle){
        new_circle->velocity = {GetRandomValue(-SPEED, SPEED) * 1.0f, GetRandomValue(-SPEED, SPEED) * 1.0f};
        new_circle->radius = GetRandomValue(5, 10);
        new_circle->mass = 1;
        new_circle->inverse_mass = 1;
    } else {
        new_circle->velocity = {0, 0};
        new_circle->radius = 20;
        new_circle->mass = 10;
        new_circle->inverse_mass = 0.1f;
    }
    new_circle->color = random_color;
    new_circle->position = mouse_pos;
    return new_circle;
}

void moveCircle(Circle *entity){
    entity->position = Vector2Add(entity->position, Vector2Scale(entity->velocity, TIMESTEP));
}

void applyCircleCollision(Circle *entity1, Circle *entity2){
    Vector2 delta = Vector2Subtract(entity1->position, entity2->position);
    float distance = Vector2Length(delta);
    float minDist = entity1->radius + entity2->radius;


    Vector2 collision_normal = Vector2Scale(delta, 1.0f / distance);

    if (distance < minDist) {
        Vector2 relative_velocity = Vector2Subtract(entity1->velocity, entity2->velocity);
        float velAlongNormal = Vector2DotProduct(relative_velocity, collision_normal);

        if (velAlongNormal < 0) { 
            float j = -(1 + elasticity_coefficient) * velAlongNormal;
            j /= (entity1->inverse_mass + entity2->inverse_mass);
            Vector2 impulse = Vector2Scale(collision_normal, j);

            entity1->velocity = Vector2Add(entity1->velocity, Vector2Scale(impulse, entity1->inverse_mass));
            entity2->velocity = Vector2Subtract(entity2->velocity, Vector2Scale(impulse, entity2->inverse_mass));
        }

        // Correction to prevent overlap 
        Vector2 correction = Vector2Scale(collision_normal, (minDist - distance) / 2.0f);
        entity1->position = Vector2Add(entity1->position, correction);
        entity2->position = Vector2Subtract(entity2->position, correction);
    }
}

int main() {
    float accumulator = 0;
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Cell Indices");
    int columns = WINDOW_WIDTH/CELL_SIZE;
    int rows = WINDOW_HEIGHT/CELL_SIZE;

    GridCell grid[columns][rows];
    vector<Circle*> circles;
    int space_counter = 0;
    bool isBigCircle = false;

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        Vector2 mouse_pos = GetMousePosition();

        if(IsKeyPressed(KEY_SPACE)){
            if(space_counter < 10){
                isBigCircle = false;
                for(int i = 0; i < 10; i++){
                    Circle* c = makeRandomCircle(mouse_pos, isBigCircle);
                    circles.push_back(c);
                }
                space_counter++;
            }
            else{
                isBigCircle = true;
                Circle* c = makeRandomCircle(mouse_pos, isBigCircle);
                circles.push_back(c);
                space_counter = 0;
            }
        }
        
        accumulator += delta_time;
        while (accumulator >= TIMESTEP) {

            // Clears grid
            for (int x = 0; x < columns; x++) {
                for (int y = 0; y < rows; y++) {
                    grid[x][y].array_of_circles.clear();
                }
            }

            // Update each circle position and add circle pointer to overlapping cells
            for (size_t i = 0; i < circles.size(); ++i) {
                Circle* c = circles[i];

                applyWallCollision(c);
                moveCircle(c);

                Vector2 min_coords = getMinCircleCoords(c);
                Vector2 max_coords = getMaxCircleCoords(c);

                // Clamping to avoid out of bounds
                if (min_coords.x < 0) min_coords.x = 0;
                if (min_coords.y < 0) min_coords.y = 0;
                if (max_coords.x >= columns) max_coords.x = columns - 1;
                if (max_coords.y >= rows) max_coords.y = rows - 1;

                for (int x = min_coords.x; x <= max_coords.x ; ++x) {
                    for (int y = min_coords.y; y <= max_coords.y; ++y) {
                        grid[x][y].array_of_circles.push_back(c);
                    }
                }
            }

            // Applies collision for each circle in an overlapping grid cell
            for (int x = 0; x < columns; x++) {
                for (int y = 0; y < rows; y++) {
                    for(int i = 0; i < (int)grid[x][y].array_of_circles.size(); i++){
                        for(int j = i+1; j < (int)grid[x][y].array_of_circles.size(); j++){
                            applyCircleCollision(grid[x][y].array_of_circles[i], grid[x][y].array_of_circles[j]);
                        }
                    }
                }
            }
            accumulator -= TIMESTEP;
        }

        BeginDrawing();
        ClearBackground(WHITE);
        
        //Draws the grid
        for(int i = 0; i < columns; i++){
            for(int j = 0; j < rows; j++){
                DrawCell(grid[i][j], i, j);                 
            }
        }

        //Draws the circles
        for(int i = 0; i < circles.size(); i++){
            DrawCircle(circles[i]->position.x, circles[i]->position.y, circles[i]->radius, circles[i]->color);
        }

        //Draws the total number of circles
        DrawText(TextFormat("%d", circles.size()), 0, 0, 32, GREEN);
        
        EndDrawing();
    }

    //Clears memory
    for (auto c : circles) {
        delete c;
    }
    circles.clear();

    CloseWindow();
    return 0;
}