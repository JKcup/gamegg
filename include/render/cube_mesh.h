#pragma once

struct Vertex {
    float x, y, z;
};

struct CubeMesh {
    static constexpr Vertex vertices[] = {
        {0, 0, 0},// 0
        {1, 0, 0},// 1
        {1, 1, 0},// 2
        {0, 1, 0},// 3
        {0, 0, 1},// 4
        {1, 0, 1},// 5
        {1, 1, 1},// 6
        {0, 1, 1}// 7
    };

    static constexpr unsigned int indices[] = {
        0, 1, 2,// 0
        2, 3, 0,// 1
        4, 6, 5,// 2
        6, 4, 7,// 3
        0, 3, 7,// 4
        7, 4, 0,// 5
        1, 5, 6,// 6
        6, 2, 1,// 7
        0, 4, 5,// 8
        5, 1, 0,// 9
        3, 2, 6,// 10
        6, 7, 3// 11
    };
};