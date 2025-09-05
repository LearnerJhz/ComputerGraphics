
#define _CRT_SECURE_NO_WARNINGS
#define GLUT_DISABLE_ATEXIT_HACK
#include<iostream>
using namespace std;
#include<tuple>
#include <vector>
#include <algorithm>
#include "GLUT.H"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include<malloc.h>
#include "freeform_head.h"
#include "My_3DVector5.0.h"
#include"light.h"
#include<omp.h>
#include <thread>
#include <mutex>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include"stb_image_write.h"
#include <chrono>
#include <functional>
#include <queue>
#include <condition_variable>
#include <atomic>
#include <future>

//#include "My_3DVector.h"
#define EPSILON 1e-4
#define WINDOW_WIDTH  600
#define WINDOW_HEIGHT 500

#define MAX 0//递归次数
int judgeq = 1;
int judgee = 1;
int judge0 = 1;
int judgex = 1;
int judgez = 1;
int judge3 = 1;
int judge4 = 1;
int judge5 = 1;
int judge6 = 1;
int judge7 = 1;
int judge8 = 1;
int judge9 = 1;
int t = 1;
int u = 1;
int i = 1;
int shadow = 1;
int nearplane_width = 800; //视景体宽度
int nearplane_height = 600; //视景体高度
int nearplane_distance = 500; //视景体近平面与视点距离
int farplane_distance = nearplane_distance + 300; //视景体远平面与视点距离

// 线框选色
int colorR = 255, colorG = 128, colorB = 0;

typedef struct dp {
	float z;
	Vertex pointz;
}dp;
dp Szbuffernew[WINDOW_WIDTH][WINDOW_HEIGHT];

// 模拟RGB帧缓冲区
float Spixels[WINDOW_WIDTH][WINDOW_HEIGHT * 3];
// 模拟z缓冲区
#define WINDOW_WIDTHnew WINDOW_WIDTH*5
#define WINDOW_HEIGHTnew WINDOW_HEIGHT*5
float Szbuffer[WINDOW_WIDTH][WINDOW_HEIGHT];
float Szbufferlight[WINDOW_WIDTHnew][WINDOW_HEIGHTnew];

vector<Body*> models;
vector<Body*> Project_models;
lightvec_color Ambient(0.5f, 0.5f, 0.5f);//环境光
lightvec_color Light(0.8f, 0.8f, 0.8f);//点光

lightvec_color perAmbient(0.05f, 0.05f, 0.05f);
lightvec_color perLight(0.05f, 0.05f, 0.05f);//点光


//Vertex lightposition = { 500,20,300 };
Vertex lightposition = { 250,200,500 };
Vertex viewposition = { 0,0,600 };
Vertex origionlightcoord = { lightposition.x - viewposition.z,lightposition.y,lightposition.z};

lightvec p{ 0.1f, 0.1f, 0.1f };
lightvec ambient(0.2f, 0.2f, 0.2f);
lightvec light(1.0f, 1.0f, 1.0f);    // 点光源颜色（RGB）
lightvec tex(1, 0, 0);     // 材质
//lightvec tex(0, 1, 1);  
float shininess = 42.0f;             // 高光系数
//phonglighting phong(ambient, light, tex, shininess);

//裁剪多边形顶点坐标
//每条边都是直线
#define clipping_polygon_point_count 4//窗口
//#define subject_polygon_point_count 6//tu xing
Vertex clipping_polygon[clipping_polygon_point_count];
//struct my_homogeneous_point subject_polygon[subject_polygon_point_count];
///struct my_homogeneous_point* newclipping_polygon = new my_homogeneous_point[30];
//struct my_homogeneous_point* newsubject_polygon = new my_homogeneous_point[30];
//std::vector<tuple<double,double,double>> clipped_face;// 全局变量存储单个面的点，每次运行后在函数中clear
std::vector<Vertex> clipped_face;

Body object[1];
Body object1, Project_object1, changeobject1, Project_changeobject1;
Body object2, Project_object2;
Body Project_object[1];
Body ortho_object[1];
Body object3, Project_object3;
Body object4, Project_object4;
Body object5, Project_object5;
Body object6, Project_object6;
Body object7, Project_object7;
Body object8, Project_object8;
Body object9, Project_object9;
Body object10, Project_object10;
Body Box[2];
Body Project_Box[2];//存储投影矩阵
Body ortho_Box[2];

//存储多边形交点
//struct iPoint* cur_intersections = new struct iPoint[30];
//int intersection_count = 0;


void DDA(int x0, int y0, int x1, int y1)
{
	float dx = x1 - x0;
	float dy = y1 - y0;
	float xf = x0;
	float yf = y0;
	if (dx != 0)
	{
		float k = dy / dx;
		if (k <= 1 && k >= -1)
		{
			if (xf < x1)
			{
				while (xf < x1)
				{
					int  xr = (floor)(xf + 0.5);
					int yr = (floor)(yf + 0.5);
					glVertex2i(xr, yr);
					xf += 1;
					yf += k;
				}
			}
			else
			{
				while (xf > x1)
				{
					int  xr = (floor)(xf - 0.5);
					int yr = (floor)(yf - 0.5);
					glVertex2i(xr, yr);
					xf -= 1;
					yf -= k;
				}
			}
		}
		else
		{
			float k = dx / dy;
			if (yf < y1)
			{
				while (yf < y1)
				{
					int  xr = (floor)(xf + 0.5);
					int yr = (floor)(yf + 0.5);
					glVertex2i(xr, yr);
					yf += 1;
					xf += k;
				}
			}
			else
			{
				while (yf > y1)
				{
					int  xr = (floor)(xf - 0.5);
					int yr = (floor)(yf - 0.5);
					glVertex2i(xr, yr);
					yf -= 1;
					xf -= k;
				}

			}
		}
	}
	else
	{
		float k = 0;
		if (yf < y1)
		{
			while (yf < y1)
			{
				int  xr = (floor)(xf + 0.5);
				int yr = (floor)(yf + 0.5);
				glVertex2i(xr, yr);
				yf += 1;
				xf += k;
			}
		}
		else
		{
			while (yf > y1)
			{
				int  xr = (floor)(xf - 0.5);
				int yr = (floor)(yf - 0.5);
				glVertex2i(xr, yr);
				yf -= 1;
				xf -= k;
			}
		}
	}
}

//初始化正方形顶点坐标
void init(void)
{
	clipping_polygon[0].x = -WINDOW_WIDTH/2;
	clipping_polygon[0].y = -WINDOW_HEIGHT/2;
	clipping_polygon[0].z = 0;
	clipping_polygon[0].ratio = 1;

	clipping_polygon[1].x = WINDOW_WIDTH / 2;
	clipping_polygon[1].y = -WINDOW_HEIGHT / 2;
	clipping_polygon[1].z = 0;
	clipping_polygon[1].ratio = 1;

	clipping_polygon[2].x = WINDOW_WIDTH / 2;
	clipping_polygon[2].y = WINDOW_HEIGHT / 2;
	clipping_polygon[2].z = 0;
	clipping_polygon[2].ratio = 1;

	clipping_polygon[3].x = -WINDOW_WIDTH / 2;
	clipping_polygon[3].y = WINDOW_HEIGHT / 2;
	clipping_polygon[3].z = 0;
	clipping_polygon[3].ratio = 1;

	//clipping_polygon[0].x = 0;
	//clipping_polygon[0].y = 0;
	//clipping_polygon[0].z = 0;
	//clipping_polygon[0].ratio = 1;

	//clipping_polygon[1].x = 250;
	//clipping_polygon[1].y = 0;
	//clipping_polygon[1].z = 0;
	//clipping_polygon[1].ratio = 1;

	//clipping_polygon[2].x = 250;
	//clipping_polygon[2].y = 200;
	//clipping_polygon[2].z = 0;
	//clipping_polygon[2].ratio = 1;

	//clipping_polygon[3].x = 0;
	//clipping_polygon[3].y = 200;
	//clipping_polygon[3].z = 0;
	//clipping_polygon[3].ratio = 1;

	// 第一个长方体
	Box[0].faces[0].points[0] = { 0, 40, 0, 1 };
	Box[0].faces[0].points[1] = { 0, 40, 40, 1 };
	Box[0].faces[0].points[2] = { 80, 40, 40, 1 };
	Box[0].faces[0].points[3] = { 80, 40, 0, 1 };
	Box[0].faces[0].color = { 255, 255, 0 };

	Box[0].faces[1].points[0] = { 0, 40, 40, 1 };
	Box[0].faces[1].points[1] = { 0, 0, 40, 1 };
	Box[0].faces[1].points[2] = { 80, 0, 40, 1 };
	Box[0].faces[1].points[3] = { 80, 40, 40, 1 };
	Box[0].faces[1].color = { 0, 255, 0 };

	Box[0].faces[2].points[0] = { 0, 0, 0, 1 };
	Box[0].faces[2].points[1] = { 80, 0, 0, 1 };
	Box[0].faces[2].points[2] = { 80, 0, 40, 1 };
	Box[0].faces[2].points[3] = { 0, 0, 40, 1 };
	Box[0].faces[2].color = { 255, 0, 0 };

	Box[0].faces[3].points[0] = { 0, 40, 0, 1 };
	Box[0].faces[3].points[1] = { 80, 40, 0, 1 };
	Box[0].faces[3].points[2] = { 80, 0, 0, 1 };
	Box[0].faces[3].points[3] = { 0, 0, 0, 1 };
	Box[0].faces[3].color = { 0, 255, 0 };

	Box[0].faces[4].points[0] = { 0, 40, 0, 1 };
	Box[0].faces[4].points[1] = { 0, 0, 0, 1 };
	Box[0].faces[4].points[2] = { 0, 0, 40, 1 };
	Box[0].faces[4].points[3] = { 0, 40, 40, 1 };
	Box[0].faces[4].color = { 0, 0, 255 };

	Box[0].faces[5].points[0] = { 80, 40, 40, 1 };
	Box[0].faces[5].points[1] = { 80, 0, 40, 1 };
	Box[0].faces[5].points[2] = { 80, 0, 0, 1 };
	Box[0].faces[5].points[3] = { 80, 40, 0, 1 };
	Box[0].faces[5].color = { 0, 0, 255 };

	//第二个
	Box[1].faces[0].points[0] = { -80, 40, -40, 1 };
	Box[1].faces[0].points[1] = { -80, 40, 0, 1 };
	Box[1].faces[0].points[2] = { 0, 40, 0, 1 };
	Box[1].faces[0].points[3] = { 0, 40, -40, 1 };
	Box[1].faces[0].color = { 0, 255, 0 };

	Box[1].faces[1].points[0] = { -80, 40, 0, 1 };
	Box[1].faces[1].points[1] = { -80, 0, 0, 1 };
	Box[1].faces[1].points[2] = { 0, 0, 0, 1 };
	Box[1].faces[1].points[3] = { 0, 40, 0, 1 };
	Box[1].faces[1].color =  { 255, 255, 0 };

	Box[1].faces[2].points[0] = { -80, 0, -40, 1 };
	Box[1].faces[2].points[1] = { 0, 0, -40, 1 };
	Box[1].faces[2].points[2] = { 0, 0, 0, 1 };
	Box[1].faces[2].points[3] = { -80, 0, 0, 1 };
	Box[1].faces[2].color = { 0, 255, 0 };

	Box[1].faces[3].points[0] = { -80, 40, -40, 1 };
	Box[1].faces[3].points[1] = { 0, 40, -40, 1 };
	Box[1].faces[3].points[2] = { 0, 0, -40, 1 };
	Box[1].faces[3].points[3] = { -80, 0, -40, 1 };
	Box[1].faces[3].color = { 255, 0, 0 };

	Box[1].faces[4].points[0] = { -80, 40, -40, 1 };
	Box[1].faces[4].points[1] = { -80, 0, -40, 1 };
	Box[1].faces[4].points[2] = { -80, 0, 0, 1 };
	Box[1].faces[4].points[3] = { -80, 40, 0, 1 };
	Box[1].faces[4].color = { 0, 0, 255 };

	Box[1].faces[5].points[0] = { 0, 40, 0, 1 };
	Box[1].faces[5].points[1] = { 0, 0, 0, 1 };
	Box[1].faces[5].points[2] = { 0, 0, -40, 1 };
	Box[1].faces[5].points[3] = { 0, 40, -40, 1 };
	Box[1].faces[5].color = { 0, 0, 255 };


	//subject_polygon[0].x = -50;
	//subject_polygon[0].y = 50;
	//subject_polygon[0].z = 0;

	//subject_polygon[1].x = 0;
	//subject_polygon[1].y = 0;
	//subject_polygon[1].z = 0;

	//subject_polygon[2].x = 75;
	//subject_polygon[2].y = 50;
	//subject_polygon[2].z = 0;

	//subject_polygon[3].x = 125;
	//subject_polygon[3].y = 150;
	//subject_polygon[3].z = 0;

	//subject_polygon[4].x = 50;
	//subject_polygon[4].y = 125;
	//subject_polygon[4].z = 0;

	//subject_polygon[5].x = 0;
	//subject_polygon[5].y = 150;
	//subject_polygon[5].z = 0;

	/*clipping_polygon[0].x = 0+33+30+9;
	clipping_polygon[0].y = 100;
	clipping_polygon[0].z = 0;
	clipping_polygon[0].ratio = 1;

	clipping_polygon[1].x = 25+33+30+9;
	clipping_polygon[1].y = 75;
	clipping_polygon[1].z = 0;
	clipping_polygon[1].ratio = 1;

	clipping_polygon[2].x = 0+33+30+9;
	clipping_polygon[2].y = 50;
	clipping_polygon[2].z = 0;
	clipping_polygon[2].ratio = 1;

	clipping_polygon[3].x = 50+33+30+9;
	clipping_polygon[3].y = 0;
	clipping_polygon[3].z = 0;
	clipping_polygon[3].ratio = 1;

	clipping_polygon[4].x = 150+33+30+9;
	clipping_polygon[4].y = 50;
	clipping_polygon[4].z = 0;
	clipping_polygon[4].ratio = 1;

	clipping_polygon[5].x = 125+33+30+9;
	clipping_polygon[5].y = 100;
	clipping_polygon[5].z = 0;
	clipping_polygon[5].ratio = 1;

	clipping_polygon[6].x = 50+33+30+9;
	clipping_polygon[6].y = 150;
	clipping_polygon[6].z = 0;
	clipping_polygon[6].ratio = 1;*/

	//clipping_polygon[0].x = 0;
	//clipping_polygon[0].y = 100;
	//clipping_polygon[0].z = 0;
	//clipping_polygon[0].ratio = 1;

	//clipping_polygon[1].x = 25;
	//clipping_polygon[1].y = 75;
	//clipping_polygon[1].z = 0;
	//clipping_polygon[1].ratio = 1;

	//clipping_polygon[2].x = 0;
	//clipping_polygon[2].y = 50;
	//clipping_polygon[2].z = 0;
	//clipping_polygon[2].ratio = 1;

	//clipping_polygon[3].x = 50;
	//clipping_polygon[3].y = 0;
	//clipping_polygon[3].z = 0;
	//clipping_polygon[3].ratio = 1;

	//clipping_polygon[4].x = 150;
	//clipping_polygon[4].y = 50;
	//clipping_polygon[4].z = 0;
	//clipping_polygon[4].ratio = 1;

	//clipping_polygon[5].x = 125;
	//clipping_polygon[5].y = 100;
	//clipping_polygon[5].z = 0;
	//clipping_polygon[5].ratio = 1;

	//clipping_polygon[6].x = 50;
	//clipping_polygon[6].y = 150;
	//clipping_polygon[6].z = 0;
	//clipping_polygon[6].ratio = 1;
}

//绘制坐标系
void draw_coordinate()
{
	//glBegin(GL_LINES);
	//glColor3f(1.0, 0.0, 0.0); //红色x轴
	//glVertex3f(nearplane_width, 0.0, 0.0);
	//glVertex3f(-nearplane_width, 0.0, 0.0);

	//glColor3f(0.0, 1.0, 0.0);//绿色y轴
	//glVertex3f(0.0, nearplane_height, 0.0);
	//glVertex3f(0.0, -nearplane_height, 0.0);
	//glEnd();
}



// 解析顶点数据并存储到 Body 结构体
void parse_vertex(char* line, Body* obj) {
	if (obj->vertex_count >= MAX_VERTICES) return;
	sscanf(line, "v %f %f %f", &obj->vertices[obj->vertex_count].x,
		&obj->vertices[obj->vertex_count].y,
		&obj->vertices[obj->vertex_count].z);
	// 如果是第一个顶点，初始化 AABB
	if (obj->vertex_count == 0) {
		obj->AABB[0] = obj->vertices[obj->vertex_count];  // AABB[0] = min point
		obj->AABB[1] = obj->vertices[obj->vertex_count];  // AABB[1] = max point
	}
	else {
		// 更新 AABB 的最小和最大值
		if (obj->vertices[obj->vertex_count].x < obj->AABB[0].x)
			obj->AABB[0].x = obj->vertices[obj->vertex_count].x;
		if (obj->vertices[obj->vertex_count].y < obj->AABB[0].y)
			obj->AABB[0].y = obj->vertices[obj->vertex_count].y;
		if (obj->vertices[obj->vertex_count].z < obj->AABB[0].z)
			obj->AABB[0].z = obj->vertices[obj->vertex_count].z;

		if (obj->vertices[obj->vertex_count].x > obj->AABB[1].x)
			obj->AABB[1].x = obj->vertices[obj->vertex_count].x;
		if (obj->vertices[obj->vertex_count].y > obj->AABB[1].y)
			obj->AABB[1].y = obj->vertices[obj->vertex_count].y;
		if (obj->vertices[obj->vertex_count].z > obj->AABB[1].z)
			obj->AABB[1].z = obj->vertices[obj->vertex_count].z;
	}
	obj->vertex_count++;
}

void parse_normal(char* line, Body* obj) {
	if (obj->normal_count >= MAX_NORMALS) return;
	sscanf(line, "vn %f %f %f", &obj->normals[obj->normal_count].x,
		&obj->normals[obj->normal_count].y,
		&obj->normals[obj->normal_count].z);
	obj->normal_count++;
}

void parse_texture(char* line, Body* obj) {
	if (obj->texcoord_count >= MAX_TEXCOORDS) return;
	sscanf(line, "vt %f %f", &obj->texcoords[obj->texcoord_count].u,
		&obj->texcoords[obj->texcoord_count].v);
	obj->texcoord_count++;
}

void parse_face(char* line, Body* obj) {
	if (obj->face_count >= MAX_FACES) return;

	int v[3], vt[3], vn[3];
	if (sscanf(line, "f %d/%d/%d %d/%d/%d %d/%d/%d", &v[0], &vt[0], &vn[0],
		&v[1], &vt[1], &vn[1],
		&v[2], &vt[2], &vn[2]) == 9) {
		for (int i = 0; i < 3; i++) {
			obj->faces[obj->face_count].v[i] = v[i] - 1;
			obj->faces[obj->face_count].vt[i] = vt[i] - 1;
			obj->faces[obj->face_count].vn[i] = vn[i] - 1;
		}
		obj->face_count++;
	}
	else if (sscanf(line, "f %d//%d %d//%d %d//%d", &v[0], &vn[0],
		&v[1], &vn[1], &v[2], &vn[2]) == 6) {
		for (int i = 0; i < 3; i++) {
			obj->faces[obj->face_count].v[i] = v[i] - 1;
			obj->faces[obj->face_count].vn[i] = vn[i] - 1;
		}
		obj->face_count++;
	}
}

void load_obj(const char* filename, Body* obj) {
	// 初始化计数器
	obj->vertex_count = 0;
	obj->normal_count = 0;
	obj->texcoord_count = 0;
	obj->face_count = 0;

	FILE* file = fopen(filename, "r");
	if (file == NULL) {
		perror("Error opening file");
		return;
	}

	char line[256];
	while (fgets(line, sizeof(line), file)) {
		line[strcspn(line, "\n")] = '\0';  // 去掉换行符

		if (strncmp(line, "v ", 2) == 0) {
			parse_vertex(line, obj);
		}
		else if (strncmp(line, "vn ", 3) == 0) {
			parse_normal(line, obj);
		}
		else if (strncmp(line, "vt ", 3) == 0) {
			parse_texture(line, obj);
		}
		else if (strncmp(line, "f ", 2) == 0) {
			parse_face(line, obj);
		}
	}
	//把点的信息存到每个面
	for (int j = 0; j < obj->face_count; j++)
	{
		int index0 = obj->faces[j].v[0];
		int index1 = obj->faces[j].v[1];
		int index2 = obj->faces[j].v[2];
		obj->faces[j].points[0].x = obj->vertices[index0].x;
		obj->faces[j].points[0].y = obj->vertices[index0].y;
		obj->faces[j].points[0].z = obj->vertices[index0].z;
		obj->faces[j].points[1].x = obj->vertices[index1].x;
		obj->faces[j].points[1].y = obj->vertices[index1].y;
		obj->faces[j].points[1].z = obj->vertices[index1].z;
		obj->faces[j].points[2].x = obj->vertices[index2].x;
		obj->faces[j].points[2].y = obj->vertices[index2].y;
		obj->faces[j].points[2].z = obj->vertices[index2].z;
	}

	fclose(file);
}

// 用于打印解析后的数据
void print_data(Body* obj) {
	printf("Vertices:\n");
	for (int i = 0; i < obj->vertex_count; i++) {
		printf("v %f %f %f\n", obj->vertices[i].x, obj->vertices[i].y, obj->vertices[i].z);
	}

	printf("\nNormals:\n");
	for (int i = 0; i < obj->normal_count; i++) {
		printf("vn %f %f %f\n", obj->normals[i].x, obj->normals[i].y, obj->normals[i].z);
	}

	printf("\nTexture Coordinates:\n");
	for (int i = 0; i < obj->texcoord_count; i++) {
		printf("vt %f %f\n", obj->texcoords[i].u, obj->texcoords[i].v);
	}

	printf("\nFaces:\n");
	for (int i = 0; i < obj->face_count; i++) {
		printf("f %d/%d/%d %d/%d/%d %d/%d/%d\n",
			obj->faces[i].v[0] + 1, obj->faces[i].vt[0] + 1, obj->faces[i].vn[0] + 1,
			obj->faces[i].v[1] + 1, obj->faces[i].vt[1] + 1, obj->faces[i].vn[1] + 1,
			obj->faces[i].v[2] + 1, obj->faces[i].vt[2] + 1, obj->faces[i].vn[2] + 1);
	}
}


//////////////////////////////////////////////齐次平移变换-所需函数//////////////////////////////////////////////
//矩阵向量相乘
struct Vertex matrix_multiply_vector(float matrix[][4], struct Vertex input_v)
{
	struct Vertex translated_v;
	translated_v.x = matrix[0][0] * input_v.x + matrix[0][1] * input_v.y + matrix[0][2] * input_v.z + matrix[0][3] * input_v.ratio;
	translated_v.y = matrix[1][0] * input_v.x + matrix[1][1] * input_v.y + matrix[1][2] * input_v.z + matrix[1][3] * input_v.ratio;
	translated_v.z = matrix[2][0] * input_v.x + matrix[2][1] * input_v.y + matrix[2][2] * input_v.z + matrix[2][3] * input_v.ratio;
	translated_v.ratio = matrix[3][0] * input_v.x + matrix[3][1] * input_v.y + matrix[3][2] * input_v.z + matrix[3][3] * input_v.ratio;
	return translated_v;
}
//镜像
void my_traslate_homogeneous_mirrorxoy(struct Vertex* polygon, int point_count)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] =  translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[2][2] = -1;

	//遍历并平移多边形每个顶点
	for (int vIndex = 0; vIndex < point_count; vIndex++)
	{
		struct Vertex input_v;
		input_v.x = polygon[vIndex].x;
		input_v.y = polygon[vIndex].y;
		input_v.z = polygon[vIndex].z;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); //平移矩阵作用到每个顶点
		polygon[vIndex].x = input_v.x;
		polygon[vIndex].y = input_v.y;
		polygon[vIndex].z = input_v.z;
		polygon[vIndex].ratio = input_v.ratio;
	}
}
//齐次平移变换
void my_traslate_homogeneous(struct Vertex* polygon, int point_count, float tx, float ty, float tz)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = tx;
	translate_matrix[1][3] = ty;
	translate_matrix[2][3] = tz;

	//遍历并平移多边形每个顶点
	for (int vIndex = 0; vIndex < point_count; vIndex++)
	{
		struct Vertex input_v;
		input_v.x = polygon[vIndex].x;
		input_v.y = polygon[vIndex].y;
		input_v.z = polygon[vIndex].z;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); //平移矩阵作用到每个顶点
		polygon[vIndex].x = input_v.x;
		polygon[vIndex].y = input_v.y;
		polygon[vIndex].z = input_v.z;
		polygon[vIndex].ratio = input_v.ratio;
	}
}
void xz_my_traslate_homogeneous(struct Vertex* polygon, int vertex_count, float theta, char k)
{
	//装配生成旋转矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	if (k == 'x' || k == 'X')//rao x zhuan
	{
		translate_matrix[1][1] = cos(theta);
		translate_matrix[1][2] = -sin(theta);
		translate_matrix[2][1] = sin(theta);
		translate_matrix[2][2] = cos(theta);

	}
	if (k == 'y' || k == 'Y')//rao y zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[2][0] = -sin(theta);
		translate_matrix[0][2] = sin(theta);
		translate_matrix[2][2] = cos(theta);
	}
	if (k == 'z' || k == 'Z')//rao z zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[1][0] = sin(theta);
		translate_matrix[0][1] = -sin(theta);
		translate_matrix[1][1] = cos(theta);
	}
	//遍历并 xuanzhuan 多边形每个顶点
	for (int vIndex = 0; vIndex < vertex_count; vIndex++)
	{
		struct Vertex input_v;
		input_v.x = polygon[vIndex].x;
		input_v.y = polygon[vIndex].y;
		input_v.z = polygon[vIndex].z;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); //xz矩阵作用到每个顶点
		polygon[vIndex].x = input_v.x;
		polygon[vIndex].y = input_v.y;
		polygon[vIndex].z = input_v.z;
		polygon[vIndex].ratio = input_v.ratio;
	}
}
void my_traslate_homogeneous_obj(Body& obj, float tx, float ty, float tz)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = tx;
	translate_matrix[1][3] = ty;
	translate_matrix[2][3] = tz;

	//遍历并平移多边形每个顶点
	int facek = obj.face_count;
	for (int i = 0; i < facek; i++) {
		for (int vIndex = 0; vIndex < 3; vIndex++)
		{
			struct Vertex input_v;
			input_v.x = obj.faces[i].points[vIndex].x;
			input_v.y = obj.faces[i].points[vIndex].y;
			input_v.z = obj.faces[i].points[vIndex].z;
			input_v.ratio = 1;
			input_v = matrix_multiply_vector(translate_matrix, input_v);
			obj.faces[i].points[vIndex].x = input_v.x;
			obj.faces[i].points[vIndex].y = input_v.y;
			obj.faces[i].points[vIndex].z = input_v.z;
		}
	}
	for (int vIndex = 0; vIndex < 2; vIndex++)
	{
		struct Vertex input_v;
		input_v.x = obj.AABB[vIndex].x;
		input_v.y = obj.AABB[vIndex].y;
		input_v.z = obj.AABB[vIndex].z;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); 
		obj.AABB[vIndex].x = input_v.x;
		obj.AABB[vIndex].y = input_v.y;
		obj.AABB[vIndex].z = input_v.z;
	}
}
void xz__my_traslate_homogeneous_obj( float theta, char k, Body &obj)
{
	//装配生成旋转矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	if (k == 'x' || k == 'X')//rao x zhuan
	{
		translate_matrix[1][1] = cos(theta);
		translate_matrix[1][2] = -sin(theta);
		translate_matrix[2][1] = sin(theta);
		translate_matrix[2][2] = cos(theta);

	}
	else if (k == 'y' || k == 'Y')//rao y zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[2][0] = -sin(theta);
		translate_matrix[0][2] = sin(theta);
		translate_matrix[2][2] = cos(theta);
	}
	else if (k == 'z' || k == 'Z')//rao z zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[1][0] = sin(theta);
		translate_matrix[0][1] = -sin(theta);
		translate_matrix[1][1] = cos(theta);
	}
	//遍历并 xuanzhuan 多边形每个顶点
	int facek = obj.face_count;
	for (int i = 0; i < facek; i++) {
		for (int vIndex = 0; vIndex < 3; vIndex++)
		{
			struct Vertex input_v;
			input_v.x = obj.faces[i].points[vIndex].x;
			input_v.y = obj.faces[i].points[vIndex].y;
			input_v.z = obj.faces[i].points[vIndex].z;
			input_v.ratio = 1;
			input_v = matrix_multiply_vector(translate_matrix, input_v); //xz矩阵作用到每个顶点
			obj.faces[i].points[vIndex].x = input_v.x;
			obj.faces[i].points[vIndex].y = input_v.y;
			obj.faces[i].points[vIndex].z = input_v.z;
		}
	}
	for (int i = 0; i < obj.normal_count; i++)
	{
		struct Vertex normal_v;
		normal_v.x = obj.normals[i].x;
		normal_v.y = obj.normals[i].y;
		normal_v.z = obj.normals[i].z;
		normal_v.ratio = 1;

		normal_v = matrix_multiply_vector(translate_matrix, normal_v); // 旋转法向量
		// 更新旋转后的法向量
		obj.normals[i].x = normal_v.x;
		obj.normals[i].y = normal_v.y;
		obj.normals[i].z = normal_v.z;
		obj.normals[i].ratio = normal_v.ratio;
	}
	//包围盒旋转
		for (int vIndex = 0; vIndex < 2; vIndex++)
		{
			struct Vertex input_v;
			input_v.x = obj.AABB[vIndex].x;
			input_v.y = obj.AABB[vIndex].y;
			input_v.z = obj.AABB[vIndex].z;
			input_v.ratio = 1;
			input_v = matrix_multiply_vector(translate_matrix, input_v); //xz矩阵作用到每个顶点
			obj.AABB[vIndex].x = input_v.x;
			obj.AABB[vIndex].y = input_v.y;
			obj.AABB[vIndex].z = input_v.z;
		}
	
}
void trans_view_to_light(Body& obj,Body &changeobj)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = -origionlightcoord.x;
	translate_matrix[1][3] = -origionlightcoord.y;
	translate_matrix[2][3] = -origionlightcoord.z;

	float translate_matrix2[4][4];
	memset(translate_matrix2, 0, sizeof(int) * 16);
	translate_matrix2[0][0] = translate_matrix2[1][1] = translate_matrix2[2][2] = translate_matrix2[3][3] = 1;//对角线赋值为1
	float theta = -3.14 / 180 * 90;
	translate_matrix2[0][0] = cos(theta);
	translate_matrix2[2][0] = -sin(theta);
	translate_matrix2[0][2] = sin(theta);
	translate_matrix2[2][2] = cos(theta);
	//遍历并平移多边形每个顶点
	int facek = obj.face_count;
	for (int i = 0; i < facek; i++) {
		for (int vIndex = 0; vIndex < 3; vIndex++)
		{
			struct Vertex polygon = obj.faces[i].points[vIndex];
			struct Vertex input_v;
			input_v.x = polygon.x;
			input_v.y = polygon.y;
			input_v.z = polygon.z;
			input_v.ratio = 1;
			input_v = matrix_multiply_vector(translate_matrix, input_v); //平移矩阵作用到每个顶点
			input_v = matrix_multiply_vector(translate_matrix2, input_v); //
			changeobj.faces[i].points[vIndex].x = input_v.x;
			changeobj.faces[i].points[vIndex].y = input_v.y;
			changeobj.faces[i].points[vIndex].z = input_v.z;
			changeobj.faces[i].points[vIndex].ratio = 1;
		}
	}
}
void trans_view(Body& obj)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = -200;
	translate_matrix[1][3] = -200;
	translate_matrix[2][3] = 0;

	float translate_matrix2[4][4];
	memset(translate_matrix2, 0, sizeof(int) * 16);
	translate_matrix2[0][0] = translate_matrix2[1][1] = translate_matrix2[2][2] = translate_matrix2[3][3] = 1;//对角线赋值为1
	float theta = -3.14 / 180 * 90;
	translate_matrix2[0][0] = cos(theta);
	translate_matrix2[2][0] = -sin(theta);
	translate_matrix2[0][2] = sin(theta);
	translate_matrix2[2][2] = cos(theta);
	//遍历并平移多边形每个顶点
	int facek = obj.face_count;
	for (int i = 0; i < facek; i++) {
		for (int vIndex = 0; vIndex < 3; vIndex++)
		{
			struct Vertex polygon = obj.faces[i].points[vIndex];
			struct Vertex input_v;
			input_v.x = polygon.x;
			input_v.y = polygon.y;
			input_v.z = polygon.z;
			input_v.ratio = 1;
			input_v = matrix_multiply_vector(translate_matrix, input_v); //平移矩阵作用到每个顶点
			input_v = matrix_multiply_vector(translate_matrix2, input_v); //
			obj.faces[i].points[vIndex].x = input_v.x;
			obj.faces[i].points[vIndex].y = input_v.y;
			obj.faces[i].points[vIndex].z = input_v.z;
			obj.faces[i].points[vIndex].ratio = 1;
		}
	}
}
struct Vertex trans_light_pos(Vertex pt)
{
	//装配生成平移矩阵 
	//float translate_matrix[4][4];
	//memset(translate_matrix, 0, sizeof(int) * 16);
	//translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	//translate_matrix[0][3] = -origionlightcoord.x;
	//translate_matrix[1][3] = -origionlightcoord.y;
	//translate_matrix[2][3] = -origionlightcoord.z;

	float translate_matrix2[4][4];
	memset(translate_matrix2, 0, sizeof(int) * 16);
	translate_matrix2[0][0] = translate_matrix2[1][1] = translate_matrix2[2][2] = translate_matrix2[3][3] = 1;//对角线赋值为1
	float theta = -3.14 / 180 * 20;
	translate_matrix2[0][0] = cos(theta);
	translate_matrix2[1][0] = sin(theta);
	translate_matrix2[0][1] = -sin(theta);
	translate_matrix2[1][1] = cos(theta);
	struct Vertex input_v;
	input_v.x = pt.x;
	input_v.y = pt.y;
	input_v.z = pt.z;
	input_v.ratio = 1;
	//input_v = matrix_multiply_vector(translate_matrix, input_v);
	input_v = matrix_multiply_vector(translate_matrix2, input_v);
	return  input_v;
}
struct Vertex trans_view_to_light_point(Vertex pt)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = -origionlightcoord.x;
	translate_matrix[1][3] = -origionlightcoord.y;
	translate_matrix[2][3] = -origionlightcoord.z;

	float translate_matrix2[4][4];
	memset(translate_matrix2, 0, sizeof(int) * 16);
	translate_matrix2[0][0] = translate_matrix2[1][1] = translate_matrix2[2][2] = translate_matrix2[3][3] = 1;//对角线赋值为1
	float theta = -3.14 / 180 * 90;
	translate_matrix2[0][0] = cos(theta);
	translate_matrix2[2][0] = -sin(theta);
	translate_matrix2[0][2] = sin(theta);
	translate_matrix2[2][2] = cos(theta);
	struct Vertex input_v;
	input_v.x = pt.x;
	input_v.y = pt.y;
	input_v.z = pt.z;
	input_v.ratio = 1;
	input_v = matrix_multiply_vector(translate_matrix, input_v);
	input_v = matrix_multiply_vector(translate_matrix2, input_v);
	return  input_v;
}
void ortho_projection_homogeneous(struct Body* body, int body_count, int face_count, int point_count,Body* ortho_Box)
{
	for (int i = 0; i < body_count; i++)
	{
		for (int j = 0; j < face_count; j++)
		{
			for (int vIndex = 0; vIndex < point_count; vIndex++)
			{
				ortho_Box[i].faces[j].points[vIndex].x = body[i].faces[j].points[vIndex].x;
				ortho_Box[i].faces[j].points[vIndex].y = body[i].faces[j].points[vIndex].y;
				ortho_Box[i].faces[j].points[vIndex].z = 0;
				ortho_Box[i].faces[j].points[vIndex].ratio = 1;
			}
		}
	}
}

//基本透视投影 投影面坐落于xoy平面重合//基本平行投影变换z=0
void perspective_projection_homogeneous( Body* body, int body_count, int face_count, int point_count, int near_plane,struct Body *Project_Box)
{
	float projection_matrix[4][4];
	memset(projection_matrix, 0, sizeof(int) * 16);
	projection_matrix[0][0] = 1;
	projection_matrix[1][1] = 1;
	projection_matrix[3][3] = 1;
	projection_matrix[3][2] = -1.0f / near_plane;
	for (int i = 0; i < body_count; i++)
	{
		for (int j = 0; j < face_count; j++)
		{
			for (int vIndex = 0; vIndex < point_count; vIndex++)
			{
				struct Vertex input_v;
				input_v.x = body[i].faces[j].points[vIndex].x;
				input_v.y = body[i].faces[j].points[vIndex].y;
				input_v.z = body[i].faces[j].points[vIndex].z;
				input_v.ratio = 1;
				float temp = input_v.z;
				input_v = matrix_multiply_vector(projection_matrix, input_v); //平移矩阵作用到每个顶点
				Project_Box[i].faces[j].points[vIndex].x = input_v.x;
				Project_Box[i].faces[j].points[vIndex].y = input_v.y;
				Project_Box[i].faces[j].points[vIndex].z = temp;
				Project_Box[i].faces[j].points[vIndex].ratio = input_v.ratio;
			}
			for (int vIndex = 0; vIndex < point_count; vIndex++)
			{
				if (Project_Box[i].faces[j].points[vIndex].ratio != 1 && Project_Box[i].faces[j].points[vIndex].ratio != 0)
				{
					Project_Box[i].faces[j].points[vIndex].x = Project_Box[i].faces[j].points[vIndex].x / (Project_Box[i].faces[j].points[vIndex].ratio / 1);
					Project_Box[i].faces[j].points[vIndex].y = Project_Box[i].faces[j].points[vIndex].y / (Project_Box[i].faces[j].points[vIndex].ratio / 1);
					Project_Box[i].faces[j].points[vIndex].ratio = 1;
				}
			}
		}
	}
}
void perspective_projection_homogeneous_obj(Body* body, int face_count, int point_count, int near_plane, struct Body* Project_Box)
{
	float projection_matrix[4][4];
	memset(projection_matrix, 0, sizeof(int) * 16);
	projection_matrix[0][0] = 1;
	projection_matrix[1][1] = 1;
	projection_matrix[3][3] = 1;
	projection_matrix[3][2] = -1.0f / near_plane;
	for (int j = 0; j < face_count; j++)
	{
		for (int vIndex = 0; vIndex < point_count; vIndex++)
		{
			struct Vertex input_v;
			input_v.x = body->faces[j].points[vIndex].x;  // 修改为指针方式访问
			input_v.y = body->faces[j].points[vIndex].y;
			input_v.z = body->faces[j].points[vIndex].z;
			input_v.ratio = 1;

			float temp = input_v.z;
			input_v = matrix_multiply_vector(projection_matrix, input_v); // 应用透视投影矩阵

			// 更新投影框体中的顶点数据
			Project_Box->faces[j].points[vIndex].x = input_v.x;
			Project_Box->faces[j].points[vIndex].y = input_v.y;
			Project_Box->faces[j].points[vIndex].z = temp;
			Project_Box->faces[j].points[vIndex].ratio = input_v.ratio;
		}

		for (int vIndex = 0; vIndex < point_count; vIndex++)
		{
			if (Project_Box->faces[j].points[vIndex].ratio != 1 && Project_Box->faces[j].points[vIndex].ratio != 0)
			{
				Project_Box->faces[j].points[vIndex].x = Project_Box->faces[j].points[vIndex].x / (Project_Box->faces[j].points[vIndex].ratio);
				Project_Box->faces[j].points[vIndex].y = Project_Box->faces[j].points[vIndex].y / (Project_Box->faces[j].points[vIndex].ratio);
				Project_Box->faces[j].points[vIndex].ratio = 1;
			}
		}
	}
}

struct Vertex perspective_light_point(Vertex pt)
{
	float projection_matrix[4][4];
	memset(projection_matrix, 0, sizeof(int) * 16);
	projection_matrix[0][0] = 1;
	projection_matrix[1][1] = 1;
	projection_matrix[3][3] = 1;
	projection_matrix[3][2] = -1.0f / nearplane_distance;
	struct Vertex input_v;
	input_v.x = pt.x;
	input_v.y = pt.y;
	input_v.z = pt.z;
	input_v.ratio = 1;
	float temp = input_v.z;
	input_v = matrix_multiply_vector(projection_matrix, input_v); // 应用透视投影矩阵
	input_v.z = temp;
	if (input_v.ratio != 1.0 && input_v.ratio != 0.0)
	{
		input_v.x = input_v.x / input_v.ratio;
		input_v.y = input_v.y / input_v.ratio;
		input_v.ratio = 1;
	}
	return  input_v;
}


bool Southdetermine_point_edge_position(Vertex edge_start_point, Vertex edge_end_point, Vertex given_point)
{
	My_3Dvector face_normal(0, 0, 1);
	My_3Dvector startLine(edge_start_point, edge_end_point);
	My_3Dvector endLine(edge_start_point, given_point);
	My_3Dvector cross_vector = startLine.cross_multiply(endLine);
	return cross_vector.dot_multiply(face_normal) >= 0 ? false : true;
}

struct Vertex compute_intersection(struct Vertex clip_start, struct Vertex clip_end, 
	struct Vertex cur_point,struct Vertex next_point)
{
	struct Vertex intersection;

	// 计算裁剪边和被裁剪边的向量
	float dx1 = clip_end.x - clip_start.x;
	float dy1 = clip_end.y - clip_start.y;

	float dx2 = next_point.x - cur_point.x;
	float dy2 = next_point.y - cur_point.y;

	// 计算向量叉积
	float denominator = dx1 * dy2 - dy1 * dx2;

	// 防止平行情况（即没有交点）
	if (fabs(denominator) < 1e-3) // 用一个较小的值作为误差容忍
	{
		intersection.x = cur_point.x; // 返回一个默认点（也可以抛出错误或其他处理方式）
		intersection.y = cur_point.y;
		intersection.z = -1;
		intersection.ratio = 1;
		return intersection;
	}

	// 计算交点的参数 t 和 u
	float t = ((cur_point.x - clip_start.x) * dy2 - (cur_point.y - clip_start.y) * dx2) / denominator;

	// 计算交点位置
	intersection.x = clip_start.x + t * dx1;
	intersection.y = clip_start.y + t * dy1;
	intersection.z = 0; // 假设 z 坐标为 0，因为这是 2D 裁剪
	intersection.ratio = 1;

	return intersection;
}

void Sutherland_Hodgman_Clipping(const struct Vertex* clipping_polygon, const struct Vertex* subject_polygon, int subject_count)
{
	int clip_count = 4;
	clipped_face.clear();
	std::vector<Vertex> input_polygon(subject_polygon, subject_polygon + subject_count);
	std::vector<Vertex> output_polygon;

	for (int i = 0; i < clip_count; i++)
	{
		struct Vertex clip_start = clipping_polygon[i];
		struct Vertex clip_end = clipping_polygon[(i + 1) % clip_count];

		output_polygon.clear();

		for (size_t j = 0; j < input_polygon.size(); j++)
		{
			struct Vertex cur_point = input_polygon[j];
			struct Vertex next_point = input_polygon[(j + 1) % input_polygon.size()];

			bool cur_position = !Southdetermine_point_edge_position(clip_start, clip_end, cur_point);
			bool next_position = !Southdetermine_point_edge_position(clip_start, clip_end, next_point);

			if (cur_position && next_position)
			{
				output_polygon.push_back(next_point);
			}
			else if (cur_position && !next_position)
			{
				struct Vertex intersection = compute_intersection(clip_start, clip_end, cur_point, next_point);
				if (intersection.z != -1) {
					
					output_polygon.push_back(intersection);
				}
			}
			else if (!cur_position && next_position)
			{
				struct Vertex intersection = compute_intersection(clip_start, clip_end, cur_point, next_point);
				if (intersection.z != -1) {
					output_polygon.push_back(intersection);
					output_polygon.push_back(next_point);
				}
			}
		}

		// 更新 input_polygon 为当前裁剪结果
		input_polygon = output_polygon;
	}

	// 将最终结果输出到 clipped_polygon
	clipped_face.insert(clipped_face.begin(), output_polygon.begin(), output_polygon.end());
}
Vertex* transform(std::vector<Vertex> result_face)
{
	Vertex* result = new Vertex[result_face.size()];
	if (!result_face.empty())
	{
		memcpy(result, &result_face[0], result_face.size() * sizeof(Vertex));
	}
	return result;
}
void Draw_face(vector<Vertex> face_point, int point_count)
{
	glColor3f(0, 0, 0);
	glBegin(GL_LINE_LOOP);
	for (int vindex = 0; vindex < point_count; vindex++)
	{
		glVertex2f(face_point[vindex].x, face_point[vindex].y);
	}
	glEnd();
}


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//定义边的结构
struct Edge {
	int ymax;
	float x;
	float dx;
	int ymin;
	int xmax;
	int xmin;
	float zmax;
	float zmin;
	Edge* next;

};
void createET(const vector<tuple<float, float, float>>& polygon, int y_start, vector<Edge*>& et)
{
	// 遍历多边形的每一条边
	for (int i = 0; i < polygon.size(); i++) {
		// 获取当前边的两个端点
		int low_index = i, up_index = (i + 1) % polygon.size();  // 上下端点的顶点索引

		// 访问 tuple 元素: get<索引>(tuple)
		if (get<1>(polygon[i]) > get<1>(polygon[up_index])) {
			swap(low_index, up_index);  // 保证 low_index 指向 y 较小的点
		}

		int xmin =get<0>(polygon[low_index]);
		int xmax = get<0>(polygon[up_index]);
		int low_y = get<1>(polygon[low_index]);
		int ymin = low_y;
		int ymax = get<1>(polygon[up_index]);
		float zmin = get<2>(polygon[low_index]);
		float zmax = get<2>(polygon[up_index]);

		// 平边处理
		if (ymax == low_y) {
			continue;
		}

		// 计算水平的 x 增量
		int dy = ymax-ymin;
		float dx;
		if (fabs(dy)>EPSILON) {
			dx =1.0* (xmax-xmin) / dy;
		}
		else {
			dx = 0; // 对于水平线，dx是无穷大的，或者直接设置为0。
		}
		float x = get<0>(polygon[low_index]);
		int near_index;
		if (low_index == i) //起始边
		{
			near_index = (i == 0 ? polygon.size() - 1 : i - 1);
		}
		else
		{
			near_index = (i + 2) % polygon.size();//下一条边
		}
		if ((get<1>(polygon[up_index]) - get<1>(polygon[low_index])) * (get<1>(polygon[near_index]) - get<1>(polygon[low_index])) < 0)
		{	//非极值点的交点，往上？下移动到另一条边
			low_y++;
			x += dx;
		}
		

		Edge* e = new Edge{ ymax,x,dx,ymin,xmax,xmin,zmax,zmin };
		if (et[low_y - y_start] != nullptr)
		{
			//e插入,按x从小到大
			Edge* temp = et[low_y - y_start];
			if (e->x < temp->x || fabs(e->x - temp->x)<EPSILON && e->dx < temp->dx)
			{
				e->next = temp;
				et[low_y - y_start] = e;
			}
			else
			{

				//找到第一个比e的x大的节点next，插入到temp之后
				Edge* next;
				while (temp != nullptr)
				{
					next = temp->next;
					if (next == nullptr || (next->x > e->x || fabs(next->x - e->x)<EPSILON && next->dx > e->dx))//找到位置
					{
						e->next = next;
						temp->next = e;
						break;
					}
					else
						temp = next;
				}
			}
		}

		//一开始就插入
		else
		{
			et[low_y - y_start] = e;
		}
	}
}
//打印有序边表
void printET(int y_start, const vector<Edge*>& et) {
	for (int i = 0; i < et.size(); i++) {
		//cout << i << endl;
		if (et[i] != nullptr) {
			cout << "y=" << y_start + i << ":" << endl;
			Edge* e = et[i];
			while (e != nullptr) {
				cout << "{" << e->ymax << ", " << e->x << ", " << e->dx << "}" << endl;
				e = e->next;
			}
			cout << endl;
		}
	}
}
//把new的边释放掉
void clearET(const vector<Edge*>& et) {
	for (int i = 0; i < et.size(); i++) {
		if (et[i] != nullptr) {
			Edge* e = et[i];
			while (e != nullptr) {
				Edge* tmp = e;
				e = e->next;
				delete tmp;
			}
		}
	}
}
//找到多边形顶点的y坐标中的最小值和最大值
void findMinMaxY(const vector<tuple<float, float, float>>& polygon, int& ymin, int& ymax)
{
	if (polygon.size() == 0)
	{
		return;
	}
	ymin = ymax = get<1>(polygon[0]);
	for (int i = 0; i < polygon.size(); i++) {
		if (get<1>(polygon[i]) < ymin)
			ymin = get<1>(polygon[i]);
		if (get<1>(polygon[i]) > ymax)
			ymax = get<1>(polygon[i]);
	}
}



//剔除算法
bool computeNormal(const Vertex* points)  //计算每个面的法向量//保留的面true
{
	
	const Vertex& v0 = points[0];
	const Vertex& v1 = points[1];
	const Vertex& v2 = points[2];
	Vertex v = { points[0].x - viewposition.x,points[0].y - viewposition.y,points[0].z - viewposition.z };
	Vertex edge1;
	edge1.x = v1.x - v0.x;
	edge1.y = v1.y - v0.y;
	edge1.z = v1.z - v0.z;
	edge1.ratio = 0;  //第一个向量

	Vertex edge2;
	edge2.x = v2.x - v0.x;
	edge2.y = v2.y - v0.y;
	edge2.z = v2.z - v0.z;
	edge2.ratio = 0;  //第二个向量

	// 叉乘计算法线
	Vertex normal;
	normal.x = edge1.y * edge2.z - edge1.z * edge2.y;
	normal.y = edge1.z * edge2.x - edge1.x * edge2.z;
	normal.z = edge1.x * edge2.y - edge1.y * edge2.x;
	normal.ratio = 0;  // 法线

	// 归一化法线向量
	float length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
	if (length > 0) {
		normal.x /= length;
		normal.y /= length;
		normal.z /= length;
	}

	float k;
	k = normal.x * v.x + normal.y * v.y + normal.z * v.z;
	return (k > 0);

}

////// 计算平面方程系数
//void calculatePlane(face fc, double* A, double* B, double* C, double* D )
//{
//	// 计算两个向量
//
//	double v1x = fc.points[1].x - fc.points[0].x;
//	double v1y = fc.points[1].y - fc.points[0].y;
//	double v1z = fc.points[1].z - fc.points[0].z;
//
//	double v2x = fc.points[2].x - fc.points[0].x;
//	double v2y = fc.points[2].y - fc.points[0].y;
//	double v2z = fc.points[2].z - fc.points[0].z;
//
//	// 计算向量叉积，得到平面的法向量
//	*A = v1y * v2z - v1z * v2y;
//	*B = v1z * v2x - v1x * v2z;
//	*C = v1x * v2y - v1y * v2x;
//
//	// 计算 D
//	*D = -(*A * fc.points[0].x + *B * fc.points[0].y + *C * fc.points[0].z);
//
//
//	// 规范化法向量 (可选，使方程更简洁)
//	double magnitude = sqrt((*A) * (*A) + (*B) * (*B) + (*C) * (*C));
//	if (magnitude > 0) {
//		*A /= magnitude;
//		*B /= magnitude;
//		*C /= magnitude;
//		*D /= magnitude;
//	}
//}
//typedef struct {
//	double x;
//	double y;
//} Point;
//
//// 判断点是否在多边形内 (射线法)
//int isPointInPolygonRayCasting(Point p,face* fc, int n) {
//	int crossCount = 0;
//	double x1, y1, x2, y2;
//
//	for (int i = 0; i < n; i++) {
//		x1 = (*fc).points[i].x;
//		y1 = (*fc).points[i].y;
//		x2 = (*fc).points[(i + 1) % n].x; // 循环到第一个点
//		y2 = (*fc).points[(i + 1) % n].y;
//
//		// 射线与边相交的情况
//		if ((y1 <= p.y && p.y < y2) || (y2 <= p.y && p.y < y1)) {
//			double x = (p.y - y1) * (x2 - x1) / (y2 - y1) + x1;
//			if (x > p.x) {
//				crossCount++;
//			}
//		}
//	}
//	return (crossCount % 2 == 1); // 奇数则在多边形内
//}
//void zbuffer(Body bd[], int bodyct,int fct)
//{
//	// 遍历屏幕上的每一行
//	for (int i = 0; i < WINDOW_WIDTH; i++)
//	{
//		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
//		for (int j = 0; j < WINDOW_HEIGHT; j++)
//		{
//			Spixels[i][j * 3 + 0] = 255;
//			Spixels[i][j * 3 + 1] = 255;
//			Spixels[i][j * 3 + 2] = 255;
//			Szbuffer[i][j] = -999;
//			for (int p = 0; p < bodyct; p++)
//			{
//				for (int k = 0; k < fct; k++)
//				{
//					if (computeNormal(bd[p].faces[k].points))
//					{
//						continue;
//					}
//
//					Point pts = { i ,j };
//					//判断点（i，j）是否在投影多边形内
//					if (isPointInPolygonRayCasting(pts, &ortho_Box[p].faces[k], 4))
//					{
//						//ortho_Box[p]
//						double A, B, C, D;
//						calculatePlane(bd[p].faces[k], &A, &B, &C, &D);
//						float z = -(A * i + B * j + D) / C;
//						if (z > Szbuffer[i][j])
//						{
//							// 更新zbuffer的深度
//							Szbuffer[i][j] = z;
//							Spixels[i][j * 3 + 0] = bd[p].faces[k].color.r;
//							Spixels[i][j * 3 + 1] = bd[p].faces[k].color.g;
//							Spixels[i][j * 3 + 2] = bd[p].faces[k].color.b;
//						}
//						if (Szbuffer[i][j] != -999)
//						{
//							
//								//计算颜色并显示
//								glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
//								glBegin(GL_POINTS);
//								glVertex2i(i, j);
//								glEnd();
//							
//						}
//					}
//				}
//			}
//		}
//	}
//}

//扫描线填充多边形
void fillPolygon(vector<tuple<float, float, float>>& polygon, struct Color color)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edge*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	createET(polygon, ymin, et);
	//printET(ymin, et);

	vector<Edge*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			Edge* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					//if (aet[i]->x > 0) {
					//	x_start = (int)(aet[i]->x + 0.5f); // 取整
					//}
					//else {
					//	x_start = (int)(aet[i]->x - 0.5f);
					//}if (aet[i + 1]->x > 0) {
					//	x_end = (int)(aet[i + 1]->x + 0.5f);
					//}
					//else {
					//	x_end = (int)(aet[i + 1]->x - 0.5f);
					//}
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					float dz = 0;
					if (x_end - x_start != 0) {
						dz = (z2 - z1) / (x_end - x_start);
						
					}

					// 初始化z值
					float z = z1;  // z = z1, 因为 x = x_start
					for (int x = x_start; x >= x_end; x--) {

						if (z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] && x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2)
						{
							// 更新zbuffer的深度
							Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = color.r;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = color.g;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = color.b;
						}
					}
					for (int x = x_start; x <= x_end; x++) {

						if (z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] && x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2)
						{
							// 更新zbuffer的深度
							Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = color.r;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = color.g;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = color.b;
						}
					}

				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标
		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	clearET(et);
}
void Zzbuffer(Body bd[], int bodyct,int face_count,int face_point_count)
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			//Spixels[i][j * 3 + 0] = 1;
			//Spixels[i][j * 3 + 1] = 1;
			//Spixels[i][j * 3 + 2] = 1;
			Szbuffer[i][j] = -999999;
		}
	}

	for (int p = 0; p < bodyct; p++)
	{
		for (int k = 0; k < face_count; k++)
		{
			if (computeNormal(bd[p].faces[k].points))
			{
				continue;
			}
			vector<tuple<float, float, float>> polygon;
			//Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

			Sutherland_Hodgman_Clipping(clipping_polygon, Project_object[p].faces[k].points, face_point_count);

			for (int a = 0; a < clipped_face.size(); a++)
			{
				polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
			}
			glColor3f(0,255,255);
			if (judgex < 0) {
				Draw_face(clipped_face, clipped_face.size());
			}
			 
			//polygon.push_back({ Project_Box[p].faces[k].points[0].x ,Project_Box[p].faces[k].points[0].y,Project_Box[p].faces[k].points[0].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[1].x ,Project_Box[p].faces[k].points[1].y,Project_Box[p].faces[k].points[1].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[2].x ,Project_Box[p].faces[k].points[2].y,Project_Box[p].faces[k].points[2].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[3].x ,Project_Box[p].faces[k].points[3].y,Project_Box[p].faces[k].points[3].z });
			//fillPolygon(polygon, Box[p].faces[k].color);//长方体的
			fillPolygon(polygon, object[p].faces[k].color);//obj模型的
		}
	}
	if (judgez < 0) {
		for (int i = 0; i < WINDOW_WIDTH; i++)
		{
			for (int j = 0; j < WINDOW_HEIGHT; j++)
			{
				if (Szbuffer[i][j] != -999999)
				{
					//计算颜色并显示
					glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
					//glColor3f(0,0,0);
					glBegin(GL_POINTS);
					glVertex2i(i - WINDOW_WIDTH / 2, j - WINDOW_HEIGHT / 2);
					glEnd();
				}
			}
		}
	}
}



///////////////////ground插值

//定义边的结构
struct Edgelight {
	int ymax;
	float x;
	float dx;
	int ymin;
	int xmax;
	int xmin;
	float zmax;
	float zmin;
	lightvec light;
	lightvec dlight;
	Edgelight* next;

};
//把new的边释放掉
void clearETlight(const vector<Edgelight*>& et) {
	for (int i = 0; i < et.size(); i++) {
		if (et[i] != nullptr) {
			Edgelight* e = et[i];
			while (e != nullptr) {
				Edgelight* tmp = e;
				e = e->next;
				delete tmp;
			}
		}
	}
}
void createETlight(const vector<tuple<float, float, float>>& polygon, int y_start, vector<Edgelight*>& et, Body& object, int k)//k是记录第几个面
{
	// 遍历多边形的每一条边
	for (int i = 0; i < polygon.size(); i++) {
		// 获取当前边的两个端点
		int low_index = i, up_index = (i + 1) % polygon.size();  // 上下端点的顶点索引

		// 访问 tuple 元素: get<索引>(tuple)
		if (get<1>(polygon[i]) > get<1>(polygon[up_index])) {
			swap(low_index, up_index);  // 保证 low_index 指向 y 较小的点
		}

		int xmin = get<0>(polygon[low_index]);
		int xmax = get<0>(polygon[up_index]);
		int low_y = get<1>(polygon[low_index]);
		int ymin = low_y;
		int ymax = get<1>(polygon[up_index]);
		float zmin = get<2>(polygon[low_index]);
		float zmax = get<2>(polygon[up_index]);
		phonglighting phong(ambient, light, tex, shininess);
		// 获取顶点的光照参数
		Vertex plow= object.faces[k].points[low_index];
		Vertex pup= object.faces[k].points[up_index];
		int nlow = object.faces[k].vn[low_index];
		int nup = object.faces[k].vn[up_index];
		lightvec lightdir_low(lightposition.x - plow.x,
			lightposition.y - plow.y,
			lightposition.z - plow.z);
		lightdir_low=lightdir_low.normalize();//归一化
		lightvec normal_low(object.normals[nlow].x,
			object.normals[nlow].y,
			object.normals[nlow].z);
		lightvec viewdir_low(viewposition.x - plow.x, viewposition.y - plow.y, viewposition.z - plow.z); // 观察者的方向（从物体表面向外指向）
		viewdir_low=viewdir_low.normalize();
		////////////////////////////////
		lightvec lightdir_up(lightposition.x - pup.x,
			lightposition.y - pup.y,
			lightposition.z - pup.z);
		lightdir_up=lightdir_up.normalize();//归一化
		lightvec normal_up(object.normals[nup].x,
			object.normals[nup].y,
			object.normals[nup].z);
		lightvec viewdir_up(viewposition.x - pup.x, viewposition.y - pup.y, viewposition.z - pup.z); // 观察者的方向（从物体表面向外指向）
		viewdir_up=viewdir_up.normalize();
		// 计算低点和高点的光照
		lightvec result_low = phong.result_light(lightdir_low, normal_low, viewdir_low);
		lightvec result_up = phong.result_light(lightdir_up, normal_up, viewdir_up);
		
		//printf("low%f %f %f\n", result_low.x, result_low.y, result_low.z);
		//printf("up%f %f %f\n", result_up.x, result_up.y, result_up.z);
		// 平边处理
		if (ymax == low_y) {
			continue;
		}
		//lightvec deltalight = (result_up - result_low) / (ymax - ymin);
		// 计算水平的 x 增量
		int dy = ymax - ymin;
		float dx;
		lightvec deltalight = { 0,0,0 };
		if (fabs(dy) > EPSILON) {
			dx = 1.0 * (xmax - xmin) / dy;
			deltalight = (result_up - result_low) / (ymax - ymin);
		}
		else {
			dx = 0; // 对于水平线，dx是无穷大的，或者直接设置为0。
			
		}
		float x = get<0>(polygon[low_index]);
		int near_index;
		if (low_index == i) //起始边
		{
			near_index = (i == 0 ? polygon.size() - 1 : i - 1);
		}
		else
		{
			near_index = (i + 2) % polygon.size();//下一条边
		}
		if ((get<1>(polygon[up_index]) - get<1>(polygon[low_index])) * (get<1>(polygon[near_index]) - get<1>(polygon[low_index])) < 0)
		{	//非极值点的交点，往上？下移动到另一条边
			low_y++;
			x += dx;
			result_low = result_low+ deltalight;
		}


		Edgelight* e = new Edgelight{ ymax,x,dx,ymin,xmax,xmin,zmax,zmin,result_low ,deltalight };
		if (et[low_y - y_start] != nullptr)
		{
			//e插入,按x从小到大
			Edgelight* temp = et[low_y - y_start];
			if (e->x < temp->x || fabs(e->x - temp->x) < EPSILON && e->dx < temp->dx)
			{
				e->next = temp;
				et[low_y - y_start] = e;
			}
			else
			{

				//找到第一个比e的x大的节点next，插入到temp之后
				Edgelight* next;
				while (temp != nullptr)
				{
					next = temp->next;
					if (next == nullptr || (next->x > e->x || fabs(next->x - e->x) < EPSILON && next->dx > e->dx))//找到位置
					{
						e->next = next;
						temp->next = e;
						break;
					}
					else
						temp = next;
				}
			}
		}

		//一开始就插入
		else
		{
			et[low_y - y_start] = e;
		}
	}
}
//扫描线填充多边形
void fillPolygonlight(const vector<tuple<float, float, float>>& polygon, Body &object, int k)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edgelight*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	createETlight(polygon, ymin, et,object,k);
	//printET(ymin, et);
	vector<Edgelight*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			Edgelight* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					float dz = 0;
					lightvec d_light = { 0,0,0 };
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					if (x_end - x_start != 0) {
						 dz = (z2 - z1) / (x_end - x_start);
						 d_light = (aet[i + 1]->light - aet[i]->light) / (x_end - x_start);
					}
					// 初始化z值
					float z = z1; // z = z1
					lightvec lightloop = aet[i]->light;
					for (int x = x_start; x >= x_end; x--) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2&&z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] )
						{
							// 更新zbuffer的深度
							Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;
						}

					}

					for (int x = x_start; x <= x_end; x++) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2&&z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] )
						{
							// 更新zbuffer的深度
							Szbuffer[x+ WINDOW_WIDTH / 2][y+ WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;		
						}
					}
				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标
			edge->light = edge->light + edge->dlight;

		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	clearETlight(et);
}
////////////////////phong插值////////////////////////
//struct Edgelight {
//	int ymax;
//	double x;
//	double dx;
//	int ymin;
//	int xmax;
//	int xmin;
//	double zmax;
//	double zmin;
//	lightvec edgenormal;
//	lightvec dn;
//	Edgelight* next;
//
//};
////把new的边释放掉
//void clearETlight(const vector<Edgelight*>& et) {
//	for (int i = 0; i < et.size(); i++) {
//		if (et[i] != nullptr) {
//			Edgelight* e = et[i];
//			while (e != nullptr) {
//				Edgelight* tmp = e;
//				e = e->next;
//				delete tmp;
//			}
//		}
//	}
//}
//void createETlight(const vector<tuple<double, double, double>>& polygon, int y_start, vector<Edgelight*>& et, int k)//k是记录第几个面
//{
//	// 遍历多边形的每一条边
//	for (int i = 0; i < polygon.size(); i++) {
//		// 获取当前边的两个端点
//		int low_index = i, up_index = (i + 1) % polygon.size();  // 上下端点的顶点索引
//
//		// 访问 tuple 元素: get<索引>(tuple)
//		if (get<1>(polygon[i]) > get<1>(polygon[up_index])) {
//			swap(low_index, up_index);  // 保证 low_index 指向 y 较小的点
//		}
//
//		int xmin = get<0>(polygon[low_index]);
//		int xmax = get<0>(polygon[up_index]);
//		int low_y = get<1>(polygon[low_index]);
//		int ymin = low_y;
//		int ymax = get<1>(polygon[up_index]);
//		double zmin = get<2>(polygon[low_index]);
//		double zmax = get<2>(polygon[up_index]);
//
//		lightvec normal_low(normals[object[0].faces[k].vn[low_index]].x,
//			normals[object[0].faces[k].vn[low_index]].y,
//			normals[object[0].faces[k].vn[low_index]].z);		
//
//		lightvec normal_up(normals[object[0].faces[k].vn[up_index]].x,
//			normals[object[0].faces[k].vn[up_index]].y,
//			normals[object[0].faces[k].vn[up_index]].z);
//			
//
//		// 平边处理
//		if (ymax == low_y) {
//			continue;
//		}
//		lightvec dn = (normal_up - normal_low) / ((ymax - ymin) * 1.0);
//		// 计算水平的 x 增量
//		int dy = ymax - ymin;
//		double dx;
//		if (fabs(dy) > EPSILON) {
//			dx = 1.0 * (xmax - xmin) / dy;
//		}
//		else {
//			dx = 0; // 对于水平线，dx是无穷大的，或者直接设置为0。
//		}
//		double x = get<0>(polygon[low_index]);
//		int near_index;
//		if (low_index == i) //起始边
//		{
//			near_index = (i == 0 ? polygon.size() - 1 : i - 1);
//		}
//		else
//		{
//			near_index = (i + 2) % polygon.size();//下一条边
//		}
//		if ((get<1>(polygon[up_index]) - get<1>(polygon[low_index])) * (get<1>(polygon[near_index]) - get<1>(polygon[low_index])) < 0)
//		{	//非极值点的交点，往上？下移动到另一条边
//			low_y++;
//			x += dx;
//			normal_low = normal_low + dn;
//		}
//
//
//		Edgelight* e = new Edgelight{ ymax,x,dx,ymin,xmax,xmin,zmax,zmin,normal_low ,dn };
//		if (et[low_y - y_start] != nullptr)
//		{
//			//e插入,按x从小到大
//			Edgelight* temp = et[low_y - y_start];
//			if (e->x < temp->x || fabs(e->x - temp->x) < EPSILON && e->dx < temp->dx)
//			{
//				e->next = temp;
//				et[low_y - y_start] = e;
//			}
//			else
//			{
//
//				//找到第一个比e的x大的节点next，插入到temp之后
//				Edgelight* next;
//				while (temp != nullptr)
//				{
//					next = temp->next;
//					if (next == nullptr || (next->x > e->x || fabs(next->x - e->x) < EPSILON && next->dx > e->dx))//找到位置
//					{
//						e->next = next;
//						temp->next = e;
//						break;
//					}
//					else
//						temp = next;
//				}
//			}
//		}
//
//		//一开始就插入
//		else
//		{
//			et[low_y - y_start] = e;
//		}
//	}
//}
////扫描线填充多边形
//void fillPolygonlight(const vector<tuple<double, double, double>>& polygon, int k)
//{
//	int ymin, ymax;
//	findMinMaxY(polygon, ymin, ymax);
//	vector<Edgelight*> et(ymax - ymin + 1);
//	if (ymax - ymin == 0) {
//		return;
//	}
//	// 创建边表
//	createETlight(polygon, ymin, et, k);
//
//	//printET(ymin, et);
//
//	vector<Edgelight*> aet; // 当前扫描线与多边形相交的边
//	int y = ymin;
//
//	// 从ymin开始遍历每条扫描线到ymax
//	do {
//
//		if (et[y - ymin] != nullptr) {
//			Edgelight* e = et[y - ymin];
//			while (e != nullptr) {
//				aet.push_back(e); // 把边加入
//				//printf("\n push e %d  %d", e->ymax,e->xmin);
//				e = e->next;
//			}
//		}
//		if (aet.size() > 0)
//		{
//			//每两个相邻边的 x 坐标之间填充
//			for (int i = 0; i < aet.size(); i += 2)
//			{
//				// 只处理相邻边
//				if (i + 1 < aet.size())
//				{
//					int x_start;
//					int x_end;
//					x_start = (int)round(aet[i]->x);
//					x_end = (int)round(aet[i + 1]->x);
//					double z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
//					double z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
//					// 预先计算增量 (z2 - z1) / (x_end - x_start)
//					double dz = (z2 - z1) / (x_end - x_start);
//					// 初始化z值
//					double z = z1; // z = z1, 因为 x = x_start
//
//					// 获取顶点的光照参数
//					lightvec lightdir_low(lightposition.x - object[0].faces[k].points[low_index].x,
//						lightposition.y - object[0].faces[k].points[low_index].y,
//						lightposition.z - object[0].faces[k].points[low_index].z);
//					lightdir_low.normalize();//归一化
//
//					lightvec normal_low(normals[object[0].faces[k].vn[low_index]].x,
//						normals[object[0].faces[k].vn[low_index]].y,
//						normals[object[0].faces[k].vn[low_index]].z);
//					//normal_low.normalize();//归一化
//
//					lightvec lightdir_up(lightposition.x - object[0].faces[k].points[up_index].x,
//						lightposition.y - object[0].faces[k].points[up_index].y,
//						lightposition.z - object[0].faces[k].points[up_index].z);
//					lightdir_up.normalize();//归一化
//
//					lightvec normal_up(normals[object[0].faces[k].vn[up_index]].x,
//						normals[object[0].faces[k].vn[up_index]].y,
//						normals[object[0].faces[k].vn[up_index]].z);
//					//normal_up.normalize();//归一化
//
//					lightvec viewdir_low(0.0 - object[0].faces[k].points[low_index].x, 0.0 - object[0].faces[k].points[low_index].y, nearplane_distance - object[0].faces[k].points[low_index].z); // 观察者的方向（从物体表面向外指向）
//					viewdir_low.normalize();
//					lightvec viewdir_up(0.0 - object[0].faces[k].points[up_index].x, 0.0 - object[0].faces[k].points[up_index].y, nearplane_distance - object[0].faces[k].points[up_index].z); // 观察者的方向（从物体表面向外指向）
//					viewdir_up.normalize();
//					// 计算低点和高点的光照
//					lightvec result_low = phong.result_light(lightdir_low, normal_low, viewdir_low);
//					lightvec result_up = phong.result_light(lightdir_up, normal_up, viewdir_up);
//					lightvec d_light = (aet[i + 1]->light - aet[i]->light) / ((x_end - x_start) * 1.0);
//					lightvec lightloop = aet[i]->light;
//					for (int x = x_start; x >= x_end; x--) {
//
//						if (z > Szbuffer[x][y] && x >= 0 && x < WINDOW_WIDTH && y >= 0 && y < WINDOW_HEIGHT)
//						{
//							// 更新zbuffer的深度
//							Szbuffer[x][y] = z;
//							z += dz;
//
//							Spixels[x][y * 3 + 0] = lightloop.operator[](0);
//							Spixels[x][y * 3 + 1] = lightloop.operator[](1);
//							Spixels[x][y * 3 + 2] = lightloop.operator[](2);
//							lightloop = lightloop + d_light;
//
//						}
//
//					}
//
//					for (int x = x_start; x <= x_end; x++) {
//
//						if (z > Szbuffer[x][y] && x >= 0 && x < WINDOW_WIDTH && y >= 0 && y < WINDOW_HEIGHT)
//						{
//							// 更新zbuffer的深度
//							Szbuffer[x][y] = z;
//							z += dz;
//
//							Spixels[x][y * 3 + 0] = lightloop.operator[](0);
//							Spixels[x][y * 3 + 1] = lightloop.operator[](1);
//							Spixels[x][y * 3 + 2] = lightloop.operator[](2);
//							lightloop = lightloop + d_light;
//
//						}
//
//					}
//
//				}
//			}
//		}
//		for (auto temp = aet.begin(); temp != aet.end();) {
//			if ((*temp)->ymax == y) {
//				temp = aet.erase(temp); // 移除该边
//			}
//			else {
//				++temp;
//			}
//		}
//
//		//更新 x 坐标
//		for (auto& edge : aet) {
//			edge->x += edge->dx; // 根据 dx 更新 x 坐标
//			edge->light = edge->light + edge->dlight;
//
//		}
//
//		y++; // 移动到下一扫描线
//	} while (y <= ymax);
//
//	// 释放动态内存
//	clearETlight(et);
//}
void Zzbufferlight(Body &bd, int face_count, int face_point_count,Body &Project_object)
{

	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			//Spixels[i][j * 3 + 0] = 0;
			//Spixels[i][j * 3 + 1] = 0;
			//Spixels[i][j * 3 + 2] = 0;
			Szbuffer[i][j] = -999999;
		}
	}
		for (int k = 0; k < face_count; k++)
		{
			if (computeNormal(bd.faces[k].points))
			{
				continue;
			}
			vector<tuple<float, float, float>> polygon;
			//Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

			//Sutherland_Hodgman_Clipping(clipping_polygon, Project_object[p].faces[k].points, face_point_count);

			//for (int a = 0; a < clipped_face.size(); a++)
			//{
			//	polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
			//}
			//if (judgex < 0) {
			//	Draw_face(clipped_face, clipped_face.size());
			//}

			polygon.push_back({ Project_object.faces[k].points[0].x ,Project_object.faces[k].points[0].y,Project_object.faces[k].points[0].z });
			polygon.push_back({ Project_object.faces[k].points[1].x ,Project_object.faces[k].points[1].y,Project_object.faces[k].points[1].z });
			polygon.push_back({ Project_object.faces[k].points[2].x ,Project_object.faces[k].points[2].y,Project_object.faces[k].points[2].z });
			fillPolygonlight(polygon,bd,k);
			//polygon.clear();
		}
	
		for (int i = 0; i < WINDOW_WIDTH; i++)
		{
			for (int j = 0; j < WINDOW_HEIGHT ; j++)
			{
				if (Szbuffer[i][j] != -999999)
				{
					//计算颜色并显示
					glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
					glBegin(GL_POINTS);
					glVertex2i(i- WINDOW_WIDTH/2, j- WINDOW_HEIGHT/2);
					glEnd();
				}
			}
		}
	
}


void zbuffshadow(const vector<tuple<float, float, float>>& polygon)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edge*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	createET(polygon, ymin, et);
	//printET(ymin, et);
	vector<Edge*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			Edge* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					float dz = 0;
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					if (x_end - x_start != 0) {
						dz = (z2 - z1) / (x_end - x_start);
						;
					}
					// 初始化z值
					float z = z1; // z = z1

					for (int x = x_start; x >= x_end; x--) {

						if (x >= -WINDOW_WIDTHnew / 2 && x < WINDOW_WIDTHnew / 2 && y >= -WINDOW_HEIGHTnew / 2 && y < WINDOW_HEIGHTnew / 2&&z > Szbufferlight[x + WINDOW_WIDTHnew / 2][y + WINDOW_HEIGHTnew / 2] )
						{
							// 更新zbuffer的深度
							Szbufferlight[x + WINDOW_WIDTHnew / 2][y + WINDOW_HEIGHTnew / 2] = z;
							
							z += dz;

						}

					}

					for (int x = x_start; x <= x_end; x++) {

						if (x >= -WINDOW_WIDTHnew / 2 && x < WINDOW_WIDTHnew / 2 && y >= -WINDOW_HEIGHTnew / 2 && y < WINDOW_HEIGHTnew / 2 && z > Szbufferlight[x + WINDOW_WIDTHnew / 2][y + WINDOW_HEIGHTnew / 2])
						{
							// 更新zbuffer的深度
							Szbufferlight[x + WINDOW_WIDTHnew / 2][y + WINDOW_HEIGHTnew / 2] = z;

							z += dz;

						}
					}
				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标


		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	clearET(et);
}
void fillPolygonlightshadow(const vector<tuple<float, float, float>>& polygon, Body& object, int k)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edgelight*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	createETlight(polygon, ymin, et, object, k);
	//printET(ymin, et);
	vector<Edgelight*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			Edgelight* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					float dz = 0;
					lightvec d_light = { 0,0,0 };
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					if (x_end - x_start != 0) {
						dz = (z2 - z1) / (x_end - x_start);
						d_light = (aet[i + 1]->light - aet[i]->light) / (x_end - x_start);
					}
					// 初始化z值
					float z = z1; // z = z1
					lightvec lightloop = aet[i]->light;
					for (int x = x_start; x >= x_end; x--) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z)
						{
							// 更新zbuffer的深度
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z = z;
							///记录原来的位置点，相当于逆变换
							Vertex tmp = { x * (z - nearplane_distance) / (-nearplane_distance),y * (z - nearplane_distance) / (-nearplane_distance),z };
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].pointz = tmp;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;
							z += dz;
						}

					}

					for (int x = x_start; x <= x_end; x++) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z)
						{
							// 更新zbuffer的深度
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z = z;
							///记录原来的位置点，相当于逆变换
							Vertex tmp = { x * (z - nearplane_distance) / (-nearplane_distance),y * (z - nearplane_distance) / (-nearplane_distance),z };
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].pointz = tmp;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;
							z += dz;
						}
					}
				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标
			edge->light = edge->light + edge->dlight;

		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	clearETlight(et);
}
void lightshadow(Body& bd, int face_count, int face_point_count, Body& Project_object)
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Szbuffernew[i][j].z = -999999;
		}
	}
	for (int i = 0; i < WINDOW_WIDTHnew; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHTnew; j++)
		{
			Szbufferlight[i][j] = -999999;
		}
	}
	for (int k = 0; k < face_count; k++)
	{
		if (computeNormal(bd.faces[k].points))
		{
			continue;
		}
		vector<tuple<float, float, float>> polygon;
		//Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

		//Sutherland_Hodgman_Clipping(clipping_polygon, Project_object[p].faces[k].points, face_point_count);

		//for (int a = 0; a < clipped_face.size(); a++)
		//{
		//	polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
		//}
		//if (judgex < 0) {
		//	Draw_face(clipped_face, clipped_face.size());
		//}
		polygon.push_back({ Project_object.faces[k].points[0].x ,Project_object.faces[k].points[0].y,Project_object.faces[k].points[0].z });
		polygon.push_back({ Project_object.faces[k].points[1].x ,Project_object.faces[k].points[1].y,Project_object.faces[k].points[1].z });
		polygon.push_back({ Project_object.faces[k].points[2].x ,Project_object.faces[k].points[2].y,Project_object.faces[k].points[2].z });
		fillPolygonlightshadow(polygon, bd, k);
	}

	trans_view_to_light(bd, changeobject1);

	perspective_projection_homogeneous_obj(&changeobject1, object1.face_count, 3, nearplane_distance, &Project_changeobject1);

	for (int k = 0; k < face_count; k++)
	{
		if (computeNormal(changeobject1.faces[k].points))
		{
			continue;
		}
		vector<tuple<float, float, float>> polygon;
		//Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

		//Sutherland_Hodgman_Clipping(clipping_polygon, Project_changeobject1.faces[k].points, face_point_count);

		//for (int a = 0; a < clipped_face.size(); a++)
		//{
		//	polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
		//}
		//if (judgex < 0) {
		//	Draw_face(clipped_face, clipped_face.size());
		//}
		polygon.push_back({ Project_changeobject1.faces[k].points[0].x, Project_changeobject1.faces[k].points[0].y, Project_changeobject1.faces[k].points[0].z });
		polygon.push_back({ Project_changeobject1.faces[k].points[1].x, Project_changeobject1.faces[k].points[1].y, Project_changeobject1.faces[k].points[1].z });
		polygon.push_back({ Project_changeobject1.faces[k].points[2].x, Project_changeobject1.faces[k].points[2].y, Project_changeobject1.faces[k].points[2].z });
		zbuffshadow(polygon);
		//fillPolygonlightshadow(polygon, bd, k);
	}
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			if (Szbuffernew[i][j].z != -999999)
			{
				//视点的z缓冲小，显示本色，else显示黑色
					//计算颜色并显示
				Vertex tmp = trans_view_to_light_point(Szbuffernew[i][j].pointz);
				tmp = perspective_light_point(tmp);
				int newi = (int)round(tmp.x);
				int newj = (int)round(tmp.y);

				if (newi >= -WINDOW_WIDTHnew / 2 && newi < WINDOW_WIDTHnew / 2 && newj >= -WINDOW_HEIGHTnew / 2 && newj < WINDOW_HEIGHTnew / 2 &&
					tmp.z+13.5f > Szbufferlight[newi + WINDOW_WIDTHnew / 2][newj + WINDOW_HEIGHTnew / 2]) {

					glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
					glBegin(GL_POINTS);
					glVertex2i(i - WINDOW_WIDTH / 2, j - WINDOW_HEIGHT / 2);
					glEnd();
				}
				else {
					glColor3f(Spixels[i][j * 3 + 0] * 0.8, Spixels[i][j * 3 + 1] * 0.8, Spixels[i][j * 3 + 2] * 0.8);
					glColor3f(0, 0, 0);
					glBegin(GL_POINTS);
					glVertex2i(i - WINDOW_WIDTH / 2, j - WINDOW_HEIGHT / 2);
					glEnd();
				}
			}
		}
	}
}
////////////////////PBL//////////////////////////
///整合的填充和直接光照
void PBLfillPolygonlight(const vector<tuple<float, float, float>>& polygon, Body& object, int k)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edgelight*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	createETlight(polygon, ymin, et, object, k);
	//printET(ymin, et);
	vector<Edgelight*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			Edgelight* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					float dz = 0;
					lightvec d_light = { 0,0,0 };
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					if (x_end - x_start != 0) {
						dz = (z2 - z1) / (x_end - x_start);
						d_light = (aet[i + 1]->light - aet[i]->light) / (x_end - x_start);
					}
					// 初始化z值
					float z = z1; // z = z1
					lightvec lightloop = aet[i]->light;
					for (int x = x_start; x >= x_end; x--) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2])
						{
							// 更新zbuffer的深度
							Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;
						}

					}

					for (int x = x_start; x <= x_end; x++) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2])
						{
							// 更新zbuffer的深度
							Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
							z += dz;

							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2);
							lightloop = lightloop + d_light;
						}
					}
				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标
			edge->light = edge->light + edge->dlight;

		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	clearETlight(et);
}
void get_texture_Color(int index, float u, float v, Color& out);
struct PBLEdge {
	int ymax;
	float x;
	float dx;
	int ymin;
	int xmax;
	int xmin;
	float zmax;
	float zmin;
	lightvec_color light;
	lightvec_color dlight;
	Texture vt;
	Texture dtexture;
	PBLEdge* next;

};
void PBLclearET(const vector<PBLEdge*>& et) {
	for (int i = 0; i < et.size(); i++) {
		if (et[i] != nullptr) {
			PBLEdge* e = et[i];
			while (e != nullptr) {
				PBLEdge* tmp = e;
				e = e->next;
				delete tmp;
			}
		}
	}
}
void PBLcreateET(const vector<tuple<float, float, float>>& polygon, int y_start, vector<PBLEdge*>& et, Body& object, int index,int k)//k是记录第几个面
{
	// 遍历多边形的每一条边
	for (int i = 0; i < polygon.size(); i++) {
		// 获取当前边的两个端点
		int low_index = i, up_index = (i + 1) % polygon.size();  // 上下端点的顶点索引

		// 访问 tuple 元素: get<索引>(tuple)
		if (get<1>(polygon[i]) > get<1>(polygon[up_index])) {
			swap(low_index, up_index);  // 保证 low_index 指向 y 较小的点
		}

		int xmin = get<0>(polygon[low_index]);
		int xmax = get<0>(polygon[up_index]);
		int low_y = get<1>(polygon[low_index]);
		int ymin = low_y;
		int ymax = get<1>(polygon[up_index]);
		float zmin = get<2>(polygon[low_index]);
		float zmax = get<2>(polygon[up_index]);

		// 获取顶点的光照参数
		Vertex plow = object.faces[k].points[low_index];
		Vertex pup = object.faces[k].points[up_index];
		int nlow = object.faces[k].vn[low_index];
		int nup = object.faces[k].vn[up_index];
		lightvec_color lightdir_low(lightposition.x - plow.x,
			lightposition.y - plow.y,
			lightposition.z - plow.z);
		lightdir_low = lightdir_low.normalize();//归一化
		lightvec_color normal_low(object.normals[nlow].x,
			object.normals[nlow].y,
			object.normals[nlow].z);
		lightvec_color viewdir_low(viewposition.x - plow.x, viewposition.y - plow.y, viewposition.z - plow.z); // 观察者的方向（从物体表面向外指向）
		viewdir_low = viewdir_low.normalize();
		////////////////////////////////
		lightvec_color lightdir_up(lightposition.x - pup.x,
			lightposition.y - pup.y,
			lightposition.z - pup.z);
		lightdir_up = lightdir_up.normalize();//归一化
		lightvec_color normal_up(object.normals[nup].x,
			object.normals[nup].y,
			object.normals[nup].z);
		lightvec_color viewdir_up(viewposition.x - pup.x, viewposition.y - pup.y, viewposition.z - pup.z); // 观察者的方向（从物体表面向外指向）
		viewdir_up = viewdir_up.normalize();
		// 计算低点和高点的光照
		lightvec_color tex(1,1,1);     // 材质颜色（RGB）
		phonglighting_color phong3(Ambient, Light, tex, object.ka, object.kd, object.ks, object.shininess);
		lightvec_color result_low = phong3.result_light(lightdir_low, normal_low, viewdir_low);
		lightvec_color result_up = phong3.result_light(lightdir_up, normal_up, viewdir_up);

		int vlow = object.faces[k].vt[low_index];
		int vup = object.faces[k].vt[up_index];
		Texture v_low = object.texcoords[vlow];
		Texture v_up = object.texcoords[vup];
		//Color vt_low, vt_up;

		//get_texture_Color(index, v_low.u, v_low.v, vt_low);
		//get_texture_Color(index, v_up.u, v_up.v, vt_up);

		// 平边处理
		if (ymax == low_y) {
			continue;
		}
		// 计算水平的 x 增量
		int dy = ymax - ymin;
		float dx;
		lightvec_color deltalight = { 0,0,0 };
		Texture deltatexture = { 0,0 };
		if (fabs(dy) > EPSILON) {
			dx = 1.0 * (xmax - xmin) / dy;
			deltalight = (result_up - result_low) / dy;
			deltatexture = (v_up - v_low) / dy;
		}
		else {
			dx = 0; // 对于水平线，dx是无穷大的，或者直接设置为0。

		}
		float x = get<0>(polygon[low_index]);
		int near_index;
		if (low_index == i) //起始边
		{
			near_index = (i == 0 ? polygon.size() - 1 : i - 1);
		}
		else
		{
			near_index = (i + 2) % polygon.size();//下一条边
		}
		if ((get<1>(polygon[up_index]) - get<1>(polygon[low_index])) * (get<1>(polygon[near_index]) - get<1>(polygon[low_index])) < 0)
		{	//非极值点的交点，往上？下移动到另一条边
			low_y++;
			x += dx;
			result_low = result_low + deltalight;
			v_low = v_low + deltatexture;
		}


		PBLEdge* e = new PBLEdge{ ymax,x,dx,ymin,xmax,xmin,zmax,zmin,result_low ,deltalight,v_low,deltatexture };
		if (et[low_y - y_start] != nullptr)
		{
			//e插入,按x从小到大
			PBLEdge* temp = et[low_y - y_start];
			if (e->x < temp->x || fabs(e->x - temp->x) < EPSILON && e->dx < temp->dx)
			{
				e->next = temp;
				et[low_y - y_start] = e;
			}
			else
			{

				//找到第一个比e的x大的节点next，插入到temp之后
				PBLEdge* next;
				while (temp != nullptr)
				{
					next = temp->next;
					if (next == nullptr || (next->x > e->x || fabs(next->x - e->x) < EPSILON && next->dx > e->dx))//找到位置
					{
						e->next = next;
						temp->next = e;
						break;
					}
					else
						temp = next;
				}
			}
		}

		//一开始就插入
		else
		{
			et[low_y - y_start] = e;
		}
	}
}
void PBLfillPolygonall(const vector<tuple<float, float, float>>& polygon, Body& object,int index, int k)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<PBLEdge*> et(ymax - ymin + 1);
	if (ymax - ymin == 0) {
		return;
	}
	// 创建边表
	PBLcreateET(polygon, ymin, et, object,index, k);
	//printET(ymin, et);
	vector<PBLEdge*> aet; // 当前扫描线与多边形相交的边
	int y = ymin;

	// 从ymin开始遍历每条扫描线到ymax
	do {

		if (et[y - ymin] != nullptr) {
			PBLEdge* e = et[y - ymin];
			while (e != nullptr) {
				aet.push_back(e); // 把边加入
				//printf("\n push e %d  %d", e->ymax,e->xmin);
				e = e->next;
			}
		}
		if (aet.size() > 0)
		{
			//每两个相邻边的 x 坐标之间填充
			for (int i = 0; i < aet.size(); i += 2)
			{
				// 只处理相邻边
				if (i + 1 < aet.size())
				{
					int x_start;
					int x_end;
					float dz = 0;
					lightvec_color d_light = { 0,0,0 };
					Texture d_texture = { 0,0 };
					x_start = (int)round(aet[i]->x);
					x_end = (int)round(aet[i + 1]->x);
					float z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					float z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					// 预先计算增量 (z2 - z1) / (x_end - x_start)
					if (x_end - x_start != 0) {
						dz = (z2 - z1) / (x_end - x_start);
						d_light = (aet[i + 1]->light - aet[i]->light) / (x_end - x_start);
						d_texture= (aet[i + 1]->vt - aet[i]->vt) / (x_end - x_start);
						//printf("%f %f\n", d_texture.u, d_texture.v);
					}
					// 初始化z值
					float z = z1; // z = z1
					lightvec_color lightloop = aet[i]->light;
					Texture textureloop = aet[i]->vt;
					Color vt;
					//get_texture_Color(index, textureloop.u, textureloop.v, vt);
					//for (int x = x_start; x >= x_end; x--) {
					//	if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2])
					//	{
					//		// 更新zbuffer的深度
					//		Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
					//		z += dz;
					//		get_texture_Color(index, textureloop.u, textureloop.v, vt);
					//		
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0) * 0.2 + vt.r ;
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1) * 0.2 + vt.g ;
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2) * 0.2 + vt.b ;
					//		lightloop = lightloop + d_light;
					//		textureloop = textureloop+d_texture;
					//	}
					//}
					//for (int x = x_start; x <= x_end; x++) {
					//	if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2])
					//	{
					//		// 更新zbuffer的深度
					//		Szbuffer[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2] = z;
					//		z += dz;
					//		get_texture_Color(index, textureloop.u, textureloop.v, vt);
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0) * 0.2 + vt.r;
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1) * 0.2 + vt.g;
					//		Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2) * 0.2 + vt.b;
					//		lightloop = lightloop + d_light;
					//		textureloop = textureloop + d_texture;
					//	}
					//}
					for (int x = x_start; x >= x_end; x--) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z)
						{
							// 更新zbuffer的深度
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z = z;
							///记录原来的位置点，相当于逆变换
							Vertex tmp = { x * (z - nearplane_distance) / (-nearplane_distance),y * (z - nearplane_distance) / (-nearplane_distance),z };
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].pointz = tmp;
							get_texture_Color(index, textureloop.u, textureloop.v, vt);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0) * 0.2 + vt.r;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1) * 0.2 + vt.g;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2) * 0.2 + vt.b;
							lightloop = lightloop + d_light;
							z += dz;
							textureloop = textureloop + d_texture;
						}

					}

					for (int x = x_start; x <= x_end; x++) {

						if (x >= -WINDOW_WIDTH / 2 && x < WINDOW_WIDTH / 2 && y >= -WINDOW_HEIGHT / 2 && y < WINDOW_HEIGHT / 2 && z > Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z)
						{
							// 更新zbuffer的深度
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].z = z;
							///记录原来的位置点，相当于逆变换
							Vertex tmp = { x * (z - nearplane_distance) / (-nearplane_distance),y * (z - nearplane_distance) / (-nearplane_distance),z };
							Szbuffernew[x + WINDOW_WIDTH / 2][y + WINDOW_HEIGHT / 2].pointz = tmp;
							get_texture_Color(index, textureloop.u, textureloop.v, vt);
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 0] = lightloop.operator[](0) * 0.2 + vt.r;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 1] = lightloop.operator[](1) * 0.2 + vt.g;
							Spixels[x + WINDOW_WIDTH / 2][(y + WINDOW_HEIGHT / 2) * 3 + 2] = lightloop.operator[](2) * 0.2 + vt.b;
							lightloop = lightloop + d_light;
							z += dz;
							textureloop = textureloop + d_texture;
						}
					}
				}
			}
		}
		for (auto temp = aet.begin(); temp != aet.end();) {
			if ((*temp)->ymax == y) {
				temp = aet.erase(temp); // 移除该边
			}
			else {
				++temp;
			}
		}

		//更新 x 坐标
		for (auto& edge : aet) {
			edge->x += edge->dx; // 根据 dx 更新 x 坐标
			edge->light = edge->light + edge->dlight;
			edge->vt = edge->vt + edge->dtexture;
		}

		y++; // 移动到下一扫描线
	} while (y <= ymax);

	// 释放动态内存
	PBLclearET(et);
}
///纹理的算法
void PBLzbuffandlight()
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Szbuffer[i][j] = -999999;
		}
	}
	for (int i = 0; i < Project_models.size(); i++)
	{
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(Project_models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			vector<tuple<float, float, float>> polygon;
			polygon.push_back({ Project_models[i]->faces[j].points[0].x ,Project_models[i]->faces[j].points[0].y,Project_models[i]->faces[j].points[0].z });
			polygon.push_back({ Project_models[i]->faces[j].points[1].x ,Project_models[i]->faces[j].points[1].y,Project_models[i]->faces[j].points[1].z });
			polygon.push_back({ Project_models[i]->faces[j].points[2].x ,Project_models[i]->faces[j].points[2].y,Project_models[i]->faces[j].points[2].z });
			PBLfillPolygonlight(polygon, *models[i], j);
		}
	}
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			if (Szbuffer[i][j] != -999999)
			{
				//计算颜色并显示
				glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
				glBegin(GL_POINTS);
				glVertex2i(i - WINDOW_WIDTH / 2, j - WINDOW_HEIGHT / 2);
				glEnd();
			}
		}
	}
}
void PBLclip()
{
	for (int i = 0; i < Project_models.size(); i++)
	{
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(Project_models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Sutherland_Hodgman_Clipping(clipping_polygon, Project_models[i]->faces[j].points, 3);//3是面的点个数
			Draw_face(clipped_face, clipped_face.size());
		}
	}
}
//////////////////加速
std::vector<Vertex> sample_light(int numPoints, float radius) {
	std::vector<Vertex> points;
	const float phi_increment = 3.14 * (3.0f - std::sqrt(5.0f)); // 黄金角
	const float half_num_points = numPoints / 2.0f;

	for (int i = 0; i < numPoints; ++i) {
		float y = 1.0f - (i / (float)(numPoints - 1)) * 2.0f; // 从 1 到 -1 的 y 坐标
		float radiusAtY = std::sqrt(1.0f - y * y); // 计算当前 y 坐标对应的半径

		// 使用黄金角生成均匀分布的点
		float phi = phi_increment * i; // phi 角的增量

		// 计算笛卡尔坐标
		float x = radiusAtY * std::cos(phi);
		float z = radiusAtY * std::sin(phi);

		points.push_back({ x * radius, y * radius, z * radius });
	}

	return points;
}
int numPoints = 9;
float radius = 23.0f;
std::vector<Vertex> sampleOffsets = sample_light(numPoints - 1, radius);
bool get_AABB(my_3Dvector dir, Vertex start, Vertex* box);
bool get_ray_face_point(const Vertex& ray_point, const my_3Dvector& raydir, //刻画一条直线，点和方向
	const Vertex& p0, const Vertex& p1, const Vertex& p2,// 三角形顶点// 交点参数
	float& t, float& bary0, float& bary1, float& bary2);
float get_shadow(Vertex hitpoint)
{
	float t, bary1, bary2, bary3;
	float shadowrate = 1.f;//chushi 1
	int shadow = 0;
	//对周边采样
	int samplecount = 8;
	std::vector<my_3Dvector> newRaydirs;
	std::vector<Vertex> lightPositions;

	// 对lightposition周围八个点进行采样
	for (const auto& offset : sampleOffsets) {
		// 计算新采样点的方向
		my_3Dvector newRaydir(hitpoint.x - (lightposition.x + offset.x), hitpoint.y - (lightposition.y + offset.y), hitpoint.z - (lightposition.z + offset.z));


		lightPositions.push_back({ lightposition.x + offset.x, lightposition.y + offset.y,lightposition.z + offset.z });
		newRaydirs.push_back(newRaydir);
	}
	for (int r = 0; r < samplecount; r++)
	{
		my_3Dvector newraydir = newRaydirs[r];
		Vertex newlightposition = lightPositions[r];
		double maxt = hitpoint.z - newlightposition.z;
		newraydir.normalized();
		maxt /= newraydir.dz;

		bool notthisfind = true;//biaojizhegguang

		for (int i = 0; i < models.size(); i++)
		{
			if (notthisfind)
			{
				if (get_AABB(newraydir, newlightposition, models[i]->AABB))
				{
					continue;
				}

				for (int j = 0; j < models[i]->face_count; j++)
				{
					//顶点
					Vertex p1 = models[i]->faces[j].points[0];
					Vertex p2 = models[i]->faces[j].points[1];
					Vertex p3 = models[i]->faces[j].points[2];

					// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
					bool flag = get_ray_face_point(newlightposition, newraydir, p1, p2, p3, t, bary1, bary2, bary3);

					if (flag && t > 0.001f && t < maxt - 0.002f)//防止自遮挡
					{
						return 0.0;
						shadow += 1;
						notthisfind = false;
						break;
					}
				}
			}
		}
		
	}
	//全部都在里面的话就遮挡住了
	if (shadow == samplecount)
	{
		shadowrate = 0.0;
	}
	else
	{
		shadowrate = -0.125f * shadow + 1.0;
	}
	return shadowrate;
}

void accelerate_shadow(int k, int start_x, int end_x) {
	for (int i = start_x; i < end_x; i++) {
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			if (Szbuffernew[i][j].z != -999999)
			{
				float rate = get_shadow(Szbuffernew[i][j].pointz);
				//计算阴影
				Spixels[i][j * 3 + 0] = Spixels[i][j * 3 + 0] * rate;
				Spixels[i][j * 3 + 1] = Spixels[i][j * 3 + 1] * rate;
				Spixels[i][j * 3 + 2] = Spixels[i][j * 3 + 2] * rate;
			}
		}
	}
}
void use_accelerate_shadow() {
	auto start_time = std::chrono::high_resolution_clock::now();
	std::vector<std::thread> threads;
	int num = 400;
	int perk = WINDOW_WIDTH / num;

	for (int k = 0; k < num; k++) {
		int start_x =   k * perk;
		int end_x = perk * (k + 1);

		// 创建线程
		threads.push_back(std::thread(accelerate_shadow, k, start_x, end_x));
	}
	for (auto& t : threads) {
		t.join();
	}
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void PBLallpart2()
{
	for (int i = 0; i < Project_models.size(); i++)
	{
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(Project_models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			vector<tuple<float, float, float>> polygon;
			polygon.push_back({ Project_models[i]->faces[j].points[0].x ,Project_models[i]->faces[j].points[0].y,Project_models[i]->faces[j].points[0].z });
			polygon.push_back({ Project_models[i]->faces[j].points[1].x ,Project_models[i]->faces[j].points[1].y,Project_models[i]->faces[j].points[1].z });
			polygon.push_back({ Project_models[i]->faces[j].points[2].x ,Project_models[i]->faces[j].points[2].y,Project_models[i]->faces[j].points[2].z });
			PBLfillPolygonall(polygon, *models[i], i, j);
		}
	}
}
void PBLall()
{
	auto start_time = std::chrono::high_resolution_clock::now();
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Szbuffernew[i][j].z = -999999;
		}
	}
	PBLallpart2();


	//for (int i = 0; i < WINDOW_WIDTH; i++)
	//{
	//	for (int j = 0; j < WINDOW_HEIGHT; j++)
	//	{
	//		if (Szbuffernew[i][j].z != -999999)
	//		{
	//			float rate = get_shadow(Szbuffernew[i][j].pointz);
	//			//计算阴影
	//			Spixels[i][j * 3 + 0] = Spixels[i][j * 3 + 0] * rate;
	//			Spixels[i][j * 3 + 1] = Spixels[i][j * 3 + 1] * rate;
	//			Spixels[i][j * 3 + 2] = Spixels[i][j * 3 + 2] * rate;
	//		}
	//	}
	//}
	//use_accelerate_shadow();

	glBegin(GL_POINTS);
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			if (Szbuffernew[i][j].z != -999999)
			{

				//计算颜色并显示
				glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
				glVertex2i(i - WINDOW_WIDTH / 2, j - WINDOW_HEIGHT / 2);
			}
		}
	}
	glEnd();
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}







//能折射返回true; kn折射率比值，空气进入玻璃的话就是1/2比如， refracted_dir折射方向
bool is_refract_get_dir(const my_3Dvector& inlight, my_3Dvector& normal, float kn,my_3Dvector& refracted_dir)
{
	my_3Dvector uv(inlight.dx, inlight.dy, inlight.dz);
	//uv.normalized();前面已经规划好了
	float dt = uv.dot(normal);//相当于余弦cos
	float judge = 1.0 - 1.0 * kn * kn * (1 - dt * dt);//judge相当于是折射角sin值的平方
	if (judge > 0)
	{
		refracted_dir = (uv - normal * dt) * kn - normal * sqrt(judge);
		return true;
	}
	else
		return false;
}
//// 判断射线与三角形是否相交的函数
bool get_ray_face_point(const Vertex& ray_point,const my_3Dvector& raydir, //刻画一条直线，点和方向
	const Vertex& p0, const Vertex& p1,const Vertex& p2,// 三角形顶点// 交点参数
	float& t, float& bary0, float& bary1, float& bary2 )// 三角形的重心坐标bary)
{
	// 计算三角形的两个边和法向量
	my_3Dvector edge1(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
	my_3Dvector edge2(p2.x - p0.x, p2.y - p0.y, p2.z - p0.z);
	my_3Dvector normal = edge1.cross(edge2);

	// 计算线段的方向与法向量的点积,sign保证dir和facenormal是从交点发出的
	float ray_dot_facenormal = raydir.dot(normal);
	float sign;
	if (ray_dot_facenormal > 1e-6f) {
		sign = 1.0f;
	}
	else if (ray_dot_facenormal < -1e-6f) {
		sign = -1.0f;
		ray_dot_facenormal = -ray_dot_facenormal;
	}
	else {
		return false;  // 平行，不相交
	}

	// 计算偏移量
	my_3Dvector diff(ray_point.x - p0.x, ray_point.y - p0.y, ray_point.z - p0.z);
	float diff_cross_edge2 = sign * raydir.dot(diff.cross(edge2));
	if (diff_cross_edge2 < 0.0f) {
		return false;  // 不相交
	}

	float edge1_cross_diff = sign * raydir.dot(edge1.cross(diff));
	if (edge1_cross_diff < 0.0f) {
		return false;  // 不相交
	}

	if (diff_cross_edge2 + edge1_cross_diff > ray_dot_facenormal) {
		return false;  // 不相交
	}

	// 计算交点的参数
	float diff_cross_normal = -sign * diff.dot(normal);
	float inv = 1.0f / ray_dot_facenormal;
	t = diff_cross_normal * inv;
	//if (t < 0)
	//	return false;
	bary1 = diff_cross_edge2 * inv;
	bary2 = edge1_cross_diff * inv;
	bary0 = 1.0f - bary1 - bary2;
	return true;  // 射线与三角形相交
}

bool get_ray_sphere_point(const Vertex& ray_point, const my_3Dvector& raydir,
	const Vertex& center, float r, float& t)//t是最终得到的
{
	// 计算光线起点到球心的向量
	my_3Dvector L(ray_point.x - center.x, ray_point.y - center.y, ray_point.z - center.z);

	// 计算光线方向向量的平方
	float A = raydir.dot(raydir);

	// 计算 2 * (光线方向向量)·(光线起点到球心的向量)
	float B = 2.0f * raydir.dot(L);

	// 计算 (光线起点到球心的向量)·(光线起点到球心的向量) - r^2
	float C = L.dot(L) - r * r;

	// 判别式
	float judge = B * B - 4 * A * C;

	// 没有交点
	if (judge < 0.0f) {
		return false;
	}

	// 计算 t1 和 t2，即两个交点的参数值
	float sqrt_judge = sqrt(judge);
	t = (-B - sqrt_judge) / (2.0f * A);
	float t2 = (-B + sqrt_judge) / (2.0f * A);

	// t1 是得到的数值
	if (t > t2) {
		swap(t, t2);
	}

	// 返回 true，表示光线与球体有交点
	return true;
}

//自己创建一个球
typedef struct sphere
{
	Vertex center{ 35, -100, 300 };
	float r = 26.f;
	float ka = 0.2;
	float kd = 0.3;
	float ks = 0.6;
	float shininess = 42.f;
	float reflection = 0.6;
	float refraction = 1.026;
	Color materialcolor{ 1.0,1.0,1.0 };
}sphere;
sphere ball;
// 用于存储纹理的元数据
typedef struct TextureData {
	unsigned char* data;  // 纹理数据
	int width, height;  // 纹理的宽度、高度和通道数
}TextureData;
//
std::vector<TextureData> textures;//整个容器管理纹理数据;

// 加载纹理并缓存
void loadTexture(const std::string& filename) {
	int width, height;
	unsigned char* data = stbi_load(filename.c_str(), &width, &height, nullptr, 3);
	if (!data) {
		std::cerr << "Failed to load texture: " << filename << std::endl;
		return;
	}

	// 将加载的纹理数据和元数据存储到数组中
	TextureData textureData = { data, width, height };
	textures.push_back(textureData);
	return;
}
// 计算纹理颜色
void get_texture_Color(int index, float u, float v, Color& out) {
	// 加载图像
	int width = textures[index].width;
	int height = textures[index].height;
	unsigned char* image = textures[index].data;

	//纹理坐标归一化并处理
	if (u > 1.0)  u--;
	else if (u < 0.0)  u++;
	if (v > 1.0)  v--;
	else if (v < 0.0)  v++;

	// 计算像素的坐标
	int x = (int)((u)*width + 0.5);  // 水平
	int y = (int)((1.0f - v) * height + 0.5);  // 垂直方向像素坐标y轴反转

	// 确保坐标在有效范围内,不然会报错
	x = min(x, width - 1);
	y = min(y, height - 1);
	int x_up = min(x + 1, width - 1);
	int x_low = max(0, min(x - 1, width - 1));
	int y_up = min(y + 1, height - 1);
	int y_low = max(0, min(y - 1, height - 1));


	//~~~~最初的直接求
	// 获取纹理图像的颜色数据

	//int pixelIndex = (y * width + x) * 3;  // RGB格式
	//out.r = image[pixelIndex] / 255.0f;
	//out.g = image[pixelIndex + 1] / 255.0f;
	//out.b = image[pixelIndex + 2] / 255.0f;



	int indexCenter = (y * width + x) * 3;
	float rCenter = image[indexCenter] / 255.0f;
	float gCenter = image[indexCenter + 1] / 255.0f;
	float bCenter = image[indexCenter + 2] / 255.0f;


	int indexUp = (y * width + x_up) * 3;
	float rUp = image[indexUp] / 255.0f;
	float gUp = image[indexUp + 1] / 255.0f;
	float bUp = image[indexUp + 2] / 255.0f;


	int indexDown = (y * width + x_low) * 3;
	float rDown = image[indexDown] / 255.0f;
	float gDown = image[indexDown + 1] / 255.0f;
	float bDown = image[indexDown + 2] / 255.0f;

	
	int indexLeft = (y_low * width + x) * 3;
	float rLeft = image[indexLeft] / 255.0f;
	float gLeft = image[indexLeft + 1] / 255.0f;
	float bLeft = image[indexLeft + 2] / 255.0f;


	int indexRight = (y_up * width + x) * 3;
	float rRight = image[indexRight] / 255.0f;
	float gRight = image[indexRight + 1] / 255.0f;
	float bRight = image[indexRight + 2] / 255.0f;

	
	float rAvg = (rCenter + rUp + rDown + rLeft + rRight) / 5.0f;
	float gAvg = (gCenter + gUp + gDown + gLeft + gRight) / 5.0f;
	float bAvg = (bCenter + bUp + bDown + bLeft + bRight) / 5.0f;

	// 将计算得到的平均
	out.r = rAvg;
	out.g = gAvg;
	out.b = bAvg;
}
// 释放纹理数据的内存
void freeTextures() {
	for (auto& texture : textures) {
		// 释放每个纹理的数据
		if (texture.data) {
			stbi_image_free(texture.data);
		}
	}
	textures.clear();  // 清空纹理容器
}
//int main() {
//	std::string filename = "C:\\Users\\19757\\Desktop\\gg.jpg";  // 替换为实际路径
//	float u = 0.2f;  // 示例纹理坐标
//	float v = 0.8f;
//
//	Color hit;
//	getTextureColor(filename, u, v, hit);
//	
//	std::cout << "Texture Color at (" << u << ", " << v << "): "
//		<< "(" << hit.r << ", " << hit.g << ", " << hit.b << ")" << std::endl;
//
//	return 0;
//}

//传参数点，法向量，材质颜色，自己给在body里，然后每个物体的材质不同，kakdsks和shininess不同，自己给 法向量进来要归一化好的
Color gte_cur_color(Vertex vertex, my_3Dvector normal, Color material, float ka, float kd, float ks, float shininess)
{
	lightvec_color tex(material.r, material.g, material.b);     // 材质颜色（RGB）
	phonglighting_color phong(Ambient, Light, tex, ka, kd, ks, shininess);

	lightvec_color lightdir(lightposition.x - vertex.x, lightposition.y - vertex.y, lightposition.z - vertex.z);
	lightvec_color viewdir(viewposition.x - vertex.x, viewposition.y - vertex.y, viewposition.z - vertex.z);// 从物体表面到光源和视角
	lightvec_color vnormal(normal.dx, normal.dy, normal.dz);
	viewdir = viewdir.normalize();
	lightdir = lightdir.normalize();

	lightvec_color result = phong.result_light(lightdir, vnormal, viewdir);
	Color end{ result.x,result.y ,result.z };
	//printf("%f %f %f\n", end.r, end.g, end.b);
	return end;
}
//包围盒求交点，没有的话返回true
bool get_AABB(my_3Dvector dir, Vertex start, Vertex* box) {
	float ox = start.x, oy = start.y, oz = start.z;
	float dx = dir.dx, dy = dir.dy, dz = dir.dz;

	float xmin = box[0].x, ymin = box[0].y, zmin = box[0].z;
	float xmax = box[1].x, ymax = box[1].y, zmax = box[1].z;
	float tmin, tmax;
	tmin = -INFINITY;
	tmax = INFINITY;

	if (dx != 0) {
		float t1 = (xmin - ox) / dx;
		float t2 = (xmax - ox) / dx;

		if (t1 > t2) {
			float temp = t1;
			t1 = t2;
			t2 = temp;
		}

		tmin = fmax(tmin, t1);
		tmax = fmin(tmax, t2);

		if (tmin > tmax) return true;  // 没有交点
	}
	else {
		if (ox < xmin || ox > xmax) return true;  // 没有交点
	}

	if (dy != 0) {
		float t1 = (ymin - oy) / dy;
		float t2 = (ymax - oy) / dy;

		if (t1 > t2) {
			float temp = t1;
			t1 = t2;
			t2 = temp;
		}

		tmin = fmax(tmin, t1);
		tmax = fmin(tmax, t2);

		if (tmin > tmax) return true;  // 没有交点
	}
	else {
		if (oy < ymin || oy > ymax) return true;  // 没有交点
	}

	if (dz != 0) {
		float t1 = (zmin - oz) / dz;
		float t2 = (zmax - oz) / dz;

		if (t1 > t2) {
			float temp = t1;
			t1 = t2;
			t2 = temp;
		}

		tmin = fmax(tmin, t1);
		tmax = fmin(tmax, t2);

		if (tmin > tmax) return true;  // 没有交点
	}
	else {
		if (oz < zmin || oz > zmax) return true;  // 没有交点
	}

	return false;  // 有交点
}
Color ray_trace(Vertex start, my_3Dvector raydir, int count)
{
	if (count > MAX)//超过次数就停止了，光强为0;
	{
		return{ 0,0,0 };
	}
	float mint = INFINITY;//初始正无穷
	Vertex hitpoint;//交点
	my_3Dvector hitnormal;//交点的法相
	int modelindex = -1;//光交到了哪个模型，索引
	int faceindex = -1;
	float bary1, bary2, bary3;//三角形重心的参数，计算法相
	float t = -1.f;

	//先找球，是自己设置的
	bool ballflag = get_ray_sphere_point(start, raydir, ball.center, ball.r, t);
	if (ballflag && t > 0.001f)
	{
		modelindex = -2;//-2标记了球
		mint = t;
	}

	//记录找到的面的信息
	Vertex curface_point1, curface_point2, curface_point3;
	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(raydir, start, models[i]->AABB))
		{
			continue;
		}
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(start, raydir, p1, p2, p3, t, bary1, bary2, bary3);
			if (flag && t > 0.001f && t < mint)//t不能是出发点
			{
				modelindex = i;
				mint = t;
				faceindex = j;
				//赋值
				curface_point1 = p1;
				curface_point2 = p2;
				curface_point3 = p3;
			}
		}
	}
	//找完了之后
	if (modelindex == -1)//没找到，如果第一次递归，就是到背景，设置白色，不然就是表示强度为0
	{
		return count == 0 ? Color{ 1,1,1 } : Color{ 0,0,0 };
	}
	///////////////////////////////else///////////////////////
	hitpoint = { (raydir * mint).dx + start.x, (raydir * mint).dy + start.y,(raydir * mint).dz + start.z }; //获得交点
	Color cur_ray_color{ 0,0,0 };
	Color reflect_ray_color = { 0,0,0 };//初始为0;
	Color refract_ray_olor = { 0,0,0 };
	//如果找的是球
	if (modelindex == -2)
	{
		hitnormal = { hitpoint.x - ball.center.x,hitpoint.y - ball.center.y ,hitpoint.z - ball.center.z };
		hitnormal.normalized();//归一
		cur_ray_color = gte_cur_color(hitpoint, hitnormal, ball.materialcolor, ball.ka, ball.kd, ball.ks, ball.shininess);
		bool is_ray_inside = false;
		if (raydir.dot(hitnormal) > 0)
		{
			is_ray_inside = true;
			hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
		}
		//反射光的颜色
		if (!is_ray_inside)//在里面的话就不算了，！表示在外面
		{

			my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
			reflectdir.normalized();
			reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * ball.reflection;//比例设置
		}
		my_3Dvector refractdir;
		float kn = is_ray_inside ? ball.refraction : 1.f / ball.refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.9;//继续递归 比例设置
		}
		return cur_ray_color + reflect_ray_color + refract_ray_olor;
	}
	//如果是正常的物体
	int text1 = models[modelindex]->faces[faceindex].vt[0];//纹理索引和纹理
	int text2 = models[modelindex]->faces[faceindex].vt[1];
	int text3 = models[modelindex]->faces[faceindex].vt[2];
	Texture curface_text1 = models[modelindex]->texcoords[text1];
	Texture curface_text2 = models[modelindex]->texcoords[text2];
	Texture curface_text3 = models[modelindex]->texcoords[text3];

	int in0 = models[modelindex]->faces[faceindex].vn[0];//法相索引和法相
	int in1 = models[modelindex]->faces[faceindex].vn[1];
	int in2 = models[modelindex]->faces[faceindex].vn[2];
	Normal n0 = models[modelindex]->normals[in0];
	Normal n1 = models[modelindex]->normals[in1];
	Normal n2 = models[modelindex]->normals[in2];

	hitnormal = { n0.x * bary1 + n1.x * bary2 + n2.x * bary3,n0.y * bary1 + n1.y * bary2 + n2.y * bary3, n0.z * bary1 + n1.z * bary2 + n2.z * bary3, }; //获得法相
	hitnormal.normalized();//归一

	Color materialcolor = models[modelindex]->materialcolor;
	float ka = models[modelindex]->ka;
	float kd = models[modelindex]->kd;
	float ks = models[modelindex]->ks;
	float shininess = models[modelindex]->shininess;

	cur_ray_color = gte_cur_color(hitpoint, hitnormal, materialcolor, ka, kd, ks, shininess);

	//my_3Dvector newraydir;//反射和折射//////////////
	bool is_ray_inside = false;
	if (raydir.dot(hitnormal) > 0)
	{
		is_ray_inside = true;
		hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	}

	//反射光的颜色
	if (models[modelindex]->reflection > 0 && !is_ray_inside)//在里面的话就不算了，！表示在外面
	{

		my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
		reflectdir.normalized();
		reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * 0.5;//比例设置
	}

	//折射光的颜色
	if (models[modelindex]->refraction > 0)
	{
		my_3Dvector refractdir;
		float kn = is_ray_inside ? models[modelindex]->refraction : 1.f / models[modelindex]->refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.3;//继续递归 比例设置
		}
	}

	return cur_ray_color + reflect_ray_color + refract_ray_olor;
}
Color ray_trace_with_texture(Vertex start, my_3Dvector raydir, int count)
{
	if (count > MAX)//超过次数就停止了，光强为0;
	{
		return{ 0,0,0 };
	}
	float mint = INFINITY;//初始正无穷
	Vertex hitpoint;//交点
	my_3Dvector hitnormal;//交点的法相
	int modelindex = -1;//光交到了哪个模型，索引
	int faceindex = -1;
	float bary1, bary2, bary3;//三角形重心的参数，计算法相
	float t = -1.f;

	//先找球，是自己设置的
	bool ballflag = get_ray_sphere_point(start, raydir, ball.center, ball.r, t);
	if (ballflag && t > 0.001f)
	{
		modelindex = -2;//-2标记了球
		mint = t;
	}

	//记录找到的面的信息
	Vertex curface_point1, curface_point2, curface_point3;
	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(raydir, start, models[i]->AABB))
		{
			continue;
		}
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(start, raydir, p1, p2, p3, t, bary1, bary2, bary3);
			if (flag && t > 0.001f && t < mint)//t不能是出发点
			{
				modelindex = i;
				mint = t;
				faceindex = j;
				//赋值
				curface_point1 = p1;
				curface_point2 = p2;
				curface_point3 = p3;
			}
		}
	}
	//找完了之后
	if (modelindex == -1)//没找到，如果第一次递归，就是到背景，设置白色，不然就是表示强度为0
	{
		return count == 0 ? Color{ 1,1,1 } : Color{ 0,0,0 };
	}
	///////////////////////////////else///////////////////////
	hitpoint = { (raydir * mint).dx + start.x, (raydir * mint).dy + start.y,(raydir * mint).dz + start.z }; //获得交点
	Color cur_ray_color{ 0,0,0 };
	Color reflect_ray_color = { 0,0,0 };//初始为0;
	Color refract_ray_olor = { 0,0,0 };
	//如果找的是球
	if (modelindex == -2)
	{
		hitnormal = { hitpoint.x - ball.center.x,hitpoint.y - ball.center.y ,hitpoint.z - ball.center.z };
		hitnormal.normalized();//归一
		cur_ray_color = gte_cur_color(hitpoint, hitnormal, ball.materialcolor, ball.ka, ball.kd, ball.ks, ball.shininess);
		bool is_ray_inside = false;
		if (raydir.dot(hitnormal) > 0)
		{
			is_ray_inside = true;
			hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
		}
		//反射光的颜色
		if (!is_ray_inside)//在里面的话就不算了，！表示在外面
		{

			my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
			reflectdir.normalized();
			reflect_ray_color = ray_trace_with_texture(hitpoint, reflectdir, count + 1) * ball.reflection;//比例设置
		}
		my_3Dvector refractdir;
		float kn = is_ray_inside ? ball.refraction : 1.f / ball.refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace_with_texture(hitpoint, refractdir, count + 1) * 0.9;//继续递归 比例设置
		}
		return cur_ray_color + reflect_ray_color + refract_ray_olor;
	}
	//如果是正常的物体
	int text1 = models[modelindex]->faces[faceindex].vt[0];//纹理索引和纹理
	int text2 = models[modelindex]->faces[faceindex].vt[1];
	int text3 = models[modelindex]->faces[faceindex].vt[2];
	Texture curface_text1 = models[modelindex]->texcoords[text1];
	Texture curface_text2 = models[modelindex]->texcoords[text2];
	Texture curface_text3 = models[modelindex]->texcoords[text3];

	int in0 = models[modelindex]->faces[faceindex].vn[0];//法相索引和法相
	int in1 = models[modelindex]->faces[faceindex].vn[1];
	int in2 = models[modelindex]->faces[faceindex].vn[2];
	Normal n0 = models[modelindex]->normals[in0];
	Normal n1 = models[modelindex]->normals[in1];
	Normal n2 = models[modelindex]->normals[in2];

	hitnormal = { n0.x * bary1 + n1.x * bary2 + n2.x * bary3,n0.y * bary1 + n1.y * bary2 + n2.y * bary3, n0.z * bary1 + n1.z * bary2 + n2.z * bary3, }; //获得法相
	hitnormal.normalized();//归一

	Color materialcolor = models[modelindex]->materialcolor;
	float ka = models[modelindex]->ka;
	float kd = models[modelindex]->kd;
	float ks = models[modelindex]->ks;
	float shininess = models[modelindex]->shininess;


	cur_ray_color = gte_cur_color(hitpoint, hitnormal, materialcolor, ka, kd, ks, shininess);


	//获取当前点的纹理
	Texture cur_texture{ curface_text1.u * bary1 + curface_text2.u * bary2 + curface_text3.u * bary3,curface_text1.v * bary1 + curface_text2.v * bary2 + curface_text3.v * bary3 };
	Color texture_color;
	get_texture_Color(modelindex, cur_texture.u, cur_texture.v, texture_color);
	cur_ray_color = cur_ray_color * 0.2 + texture_color;

	//my_3Dvector newraydir;//反射和折射//////////////
	bool is_ray_inside = false;
	if (raydir.dot(hitnormal) > 0)
	{
		is_ray_inside = true;
		hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	}

	//反射光的颜色
	if (models[modelindex]->reflection > 0 && !is_ray_inside)//在里面的话就不算了，！表示在外面
	{

		my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
		reflectdir.normalized();
		reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * models[modelindex]->reflection;//比例设置
	}

	//折射光的颜色
	if (models[modelindex]->refraction > 0)
	{
		my_3Dvector refractdir;
		float kn = is_ray_inside ? models[modelindex]->refraction : 1.f / models[modelindex]->refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.3;//继续递归 比例设置
		}
	}

	return cur_ray_color + reflect_ray_color + refract_ray_olor;
}
Color ray_trace_with_shadow(Vertex start, my_3Dvector raydir, int count)
{
	if (count > MAX)//超过次数就停止了，光强为0;
	{
		return{ 0,0,0 };
	}
	float mint = INFINITY;//初始正无穷
	Vertex hitpoint;//交点
	my_3Dvector hitnormal;//交点的法相
	int modelindex = -1;//光交到了哪个模型，索引
	int faceindex = -1;
	float bary1, bary2, bary3;//三角形重心的参数，计算法相
	float t = -1.f;

	//先找球，是自己设置的
	bool ballflag = get_ray_sphere_point(start, raydir, ball.center, ball.r, t);
	if (ballflag && t > 0.001f)
	{
		modelindex = -2;//0标记了球
		mint = t;
	}

	//记录找到的面的信息
	Vertex curface_point1, curface_point2, curface_point3;
	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(raydir, start, models[i]->AABB))
		{
			continue;
		}
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(start, raydir, p1, p2, p3, t, bary1, bary2, bary3);
			if (flag && t > 0.001f && t < mint)//t不能是出发点
			{
				modelindex = i;
				mint = t;
				faceindex = j;
				//赋值
				curface_point1 = p1;
				curface_point2 = p2;
				curface_point3 = p3;
			}
		}
	}
	//找完了之后
	if (modelindex == -1)//没找到，如果第一次递归，就是到背景，设置白色，不然就是表示强度为0
	{
		return count == 0 ? Color{ 1,1,1 } : Color{ 0,0,0 };
	}
	///////////////////////////////else///////////////////////
	hitpoint = { (raydir * mint).dx + start.x, (raydir * mint).dy + start.y,(raydir * mint).dz + start.z }; //获得交点
	Color cur_ray_color{ 0,0,0 };
	Color reflect_ray_color = { 0,0,0 };//初始为0;
	Color refract_ray_olor = { 0,0,0 };
	//如果找的是球
	if (modelindex == -2)
	{
		hitnormal = { hitpoint.x - ball.center.x,hitpoint.y - ball.center.y ,hitpoint.z - ball.center.z };
		hitnormal.normalized();//归一
		cur_ray_color = gte_cur_color(hitpoint, hitnormal, ball.materialcolor, ball.ka, ball.kd, ball.ks, shininess);
		bool is_ray_inside = false;
		if (raydir.dot(hitnormal) > 0)
		{
			is_ray_inside = true;
			hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
		}
		//反射光的颜色
		if (!is_ray_inside)//在里面的话就不算了，！表示在外面
		{

			my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
			reflectdir.normalized();
			reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * 0.5;//比例设置
		}
		my_3Dvector refractdir;
		float kn = is_ray_inside ? ball.refraction : 1.f / ball.refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.9;//继续递归 比例设置
		}
		return cur_ray_color + reflect_ray_color + refract_ray_olor;
	}
	//如果是正常的物体

	//判断是不是阴影点
	my_3Dvector newraydir(hitpoint.x - lightposition.x, hitpoint.y - lightposition.y, hitpoint.z - lightposition.z);
	double maxt = hitpoint.z - lightposition.z;
	newraydir.normalized();
	maxt /= newraydir.dz;

	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(newraydir, lightposition, models[i]->AABB))
		{
			continue;
		}

		for (int j = 0; j < models[i]->face_count; j++)
		{
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(lightposition, newraydir, p1, p2, p3, t, bary1, bary2, bary3);

			if (flag && t > 0.001f && t < maxt - 0.002f)
			{
				//if (count > 0)
				return Color{ 0,0,0 };
				//else
				//	return Color{ -1,0,0 };//标记实现软阴影
			}
		}
	}


	int text1 = models[modelindex]->faces[faceindex].vt[0];//纹理索引和纹理
	int text2 = models[modelindex]->faces[faceindex].vt[1];
	int text3 = models[modelindex]->faces[faceindex].vt[2];
	Texture curface_text1 = models[modelindex]->texcoords[text1];
	Texture curface_text2 = models[modelindex]->texcoords[text2];
	Texture curface_text3 = models[modelindex]->texcoords[text3];

	int in0 = models[modelindex]->faces[faceindex].vn[0];//法相索引和法相
	int in1 = models[modelindex]->faces[faceindex].vn[1];
	int in2 = models[modelindex]->faces[faceindex].vn[2];
	Normal n0 = models[modelindex]->normals[in0];
	Normal n1 = models[modelindex]->normals[in1];
	Normal n2 = models[modelindex]->normals[in2];

	hitnormal = { n0.x * bary1 + n1.x * bary2 + n2.x * bary3,n0.y * bary1 + n1.y * bary2 + n2.y * bary3, n0.z * bary1 + n1.z * bary2 + n2.z * bary3, }; //获得法相
	hitnormal.normalized();//归一

	Color materialcolor = models[modelindex]->materialcolor;
	float ka = models[modelindex]->ka;
	float kd = models[modelindex]->kd;
	float ks = models[modelindex]->ks;
	float shininess = models[modelindex]->shininess;

	cur_ray_color = gte_cur_color(hitpoint, hitnormal, materialcolor, ka, kd, ks, shininess);

	//my_3Dvector newraydir;//反射和折射//////////////
	bool is_ray_inside = false;
	if (raydir.dot(hitnormal) > 0)
	{
		is_ray_inside = true;
		hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	}

	//反射光的颜色
	if (models[modelindex]->reflection > 0 && !is_ray_inside)//在里面的话就不算了，！表示在外面
	{

		my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
		reflectdir.normalized();
		reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * 0.5;//比例设置
	}

	//折射光的颜色
	if (models[modelindex]->refraction > 0)
	{
		my_3Dvector refractdir;
		float kn = is_ray_inside ? models[modelindex]->refraction : 1.f / models[modelindex]->refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.8;//继续递归 比例设置
		}
	}

	return cur_ray_color + reflect_ray_color + refract_ray_olor;
}
Color ray_trace_with_shadow_texture(Vertex start, my_3Dvector raydir, int count)
{
	if (count > MAX)//超过次数就停止了，光强为0;
	{
		return{ 0,0,0 };
	}
	float mint = INFINITY;//初始正无穷
	Vertex hitpoint;//交点
	my_3Dvector hitnormal;//交点的法相
	int modelindex = -1;//光交到了哪个模型，索引
	int faceindex = -1;
	float bary1, bary2, bary3;//三角形重心的参数，计算法相
	float t = -1.f;

	////先找球，是自己设置的
	//bool ballflag = get_ray_sphere_point(start, raydir, ball.center, ball.r, t);
	//if (ballflag && t > 0.001f)
	//{
	//	modelindex = -2;//-2标记了球
	//	mint = t;
	//}

	//记录找到的面的信息
	Vertex curface_point1, curface_point2, curface_point3;
	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(raydir, start, models[i]->AABB))
		{
			continue;
		}
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(start, raydir, p1, p2, p3, t, bary1, bary2, bary3);
			if (flag && t > 0.001f && t < mint)//t不能是出发点
			{
				modelindex = i;
				mint = t;
				faceindex = j;
				//赋值
				curface_point1 = p1;
				curface_point2 = p2;
				curface_point3 = p3;
			}
		}
	}
	//找完了之后
	if (modelindex == -1)//没找到，如果第一次递归，就是到背景，设置白色，不然就是表示强度为0
	{
		return count == 0 ? Color{ 1,1,1 } : Color{ 0,0,0 };
	}
	///////////////////////////////else///////////////////////
	hitpoint = { (raydir * mint).dx + start.x, (raydir * mint).dy + start.y,(raydir * mint).dz + start.z }; //获得交点
	Color cur_ray_color{ 0,0,0 };
	Color reflect_ray_color = { 0,0,0 };//初始为0;
	Color refract_ray_olor = { 0,0,0 };
	////如果找的是球
	//if (modelindex == -2)
	//{
	//	hitnormal = { hitpoint.x - ball.center.x,hitpoint.y - ball.center.y ,hitpoint.z - ball.center.z };
	//	hitnormal.normalized();//归一
	//	cur_ray_color = gte_cur_color(hitpoint, hitnormal, ball.materialcolor, ball.ka, ball.kd, ball.ks, shininess);
	//	bool is_ray_inside = false;
	//	if (raydir.dot(hitnormal) > 0)
	//	{
	//		is_ray_inside = true;
	//		hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	//	}
	//	//反射光的颜色
	//	if (!is_ray_inside)//在里面的话就不算了，！表示在外面
	//	{

	//		my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
	//		reflectdir.normalized();
	//		reflect_ray_color = ray_trace(hitpoint, reflectdir, count + 1) * 0.5;//比例设置
	//	}
	//	my_3Dvector refractdir;
	//	float kn = is_ray_inside ? ball.refraction : 1.f / ball.refraction;//光在外面就是kn<1
	//	bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
	//	if (is_refracte)
	//	{
	//		refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
	//		refract_ray_olor = ray_trace(hitpoint, refractdir, count + 1) * 0.9;//继续递归 比例设置
	//	}
	//	return cur_ray_color + reflect_ray_color + refract_ray_olor;
	//}
	////如果是正常的物体

	//判断是不是阴影点
	my_3Dvector newraydir(hitpoint.x - lightposition.x, hitpoint.y - lightposition.y, hitpoint.z - lightposition.z);
	double maxt = hitpoint.z - lightposition.z;
	newraydir.normalized();
	maxt /= newraydir.dz;
	if (count == 0) {//就在第一次找，实时渲染的时候用
		for (int i = 0; i < models.size(); i++)
		{
			if (get_AABB(newraydir, lightposition, models[i]->AABB))
			{
				continue;
			}
			for (int j = 0; j < models[i]->face_count; j++)
			{
				//顶点
				Vertex p1 = models[i]->faces[j].points[0];
				Vertex p2 = models[i]->faces[j].points[1];
				Vertex p3 = models[i]->faces[j].points[2];

				// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
				bool flag = get_ray_face_point(lightposition, newraydir, p1, p2, p3, t, bary1, bary2, bary3);

				if (flag && t > 0.001f && t < maxt - 0.002f)
				{
					return Color{ 0,0,0 };
				}
			}
		}
	}


	int text1 = models[modelindex]->faces[faceindex].vt[0];//纹理索引和纹理
	int text2 = models[modelindex]->faces[faceindex].vt[1];
	int text3 = models[modelindex]->faces[faceindex].vt[2];
	Texture curface_text1 = models[modelindex]->texcoords[text1];
	Texture curface_text2 = models[modelindex]->texcoords[text2];
	Texture curface_text3 = models[modelindex]->texcoords[text3];

	int in0 = models[modelindex]->faces[faceindex].vn[0];//法相索引和法相
	int in1 = models[modelindex]->faces[faceindex].vn[1];
	int in2 = models[modelindex]->faces[faceindex].vn[2];
	Normal n0 = models[modelindex]->normals[in0];
	Normal n1 = models[modelindex]->normals[in1];
	Normal n2 = models[modelindex]->normals[in2];

	hitnormal = { n0.x * bary1 + n1.x * bary2 + n2.x * bary3,n0.y * bary1 + n1.y * bary2 + n2.y * bary3, n0.z * bary1 + n1.z * bary2 + n2.z * bary3, }; //获得法相
	hitnormal.normalized();//归一

	Color materialcolor = models[modelindex]->materialcolor;
	float ka = models[modelindex]->ka;
	float kd = models[modelindex]->kd;
	float ks = models[modelindex]->ks;
	float shininess = models[modelindex]->shininess;
	//获取当前的颜色
	cur_ray_color = gte_cur_color(hitpoint, hitnormal, materialcolor, ka, kd, ks, shininess);


	//获取当前点的纹理
	Texture cur_texture{ curface_text1.u * bary1 + curface_text2.u * bary2 + curface_text3.u * bary3,curface_text1.v * bary1 + curface_text2.v * bary2 + curface_text3.v * bary3 };
	Color texture_color;
	get_texture_Color(modelindex, cur_texture.u, cur_texture.v, texture_color);
	cur_ray_color = cur_ray_color * 0.2 + texture_color;

	////my_3Dvector newraydir;//反射和折射//////////////
	//bool is_ray_inside = false;
	//if (raydir.dot(hitnormal) > 0)
	//{
	//	is_ray_inside = true;
	//	hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	//}

	////反射光的颜色
	//if (models[modelindex]->reflection > 0 && !is_ray_inside)//在里面的话就不算了，！表示在外面
	//{

	//	my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
	//	reflectdir.normalized();
	//	reflect_ray_color = ray_trace_with_shadow_texture(hitpoint, reflectdir, count + 1) * 0.5;//比例设置
	//}

	////折射光的颜色
	//if (models[modelindex]->refraction > 0)
	//{
	//	my_3Dvector refractdir;
	//	float kn = is_ray_inside ? models[modelindex]->refraction : 1.f / models[modelindex]->refraction;//光在外面就是kn<1
	//	bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
	//	if (is_refracte)
	//	{
	//		refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
	//		refract_ray_olor = ray_trace_with_shadow_texture(hitpoint, refractdir, count + 1) * 0.3;//继续递归 比例设置
	//	}
	//}

	//return cur_ray_color + reflect_ray_color + refract_ray_olor;
	return cur_ray_color ;
}

//软阴影
//一圈的偏移量

//sample_light取样，函数在前面PBL处

//std::vector<Vertex> sample_light(int numPoints, float radius) {
//	std::vector<Vertex> points;
//	const float phi_increment = 3.14 * (3.0f - std::sqrt(5.0f)); // 黄金角
//	const float half_num_points = numPoints / 2.0f;
//
//	for (int i = 0; i < numPoints; ++i) {
//		float y = 1.0f - (i / (float)(numPoints - 1)) * 2.0f; // 从 1 到 -1 的 y 坐标
//		float radiusAtY = std::sqrt(1.0f - y * y); // 计算当前 y 坐标对应的半径
//
//		// 使用黄金角生成均匀分布的点
//		float phi = phi_increment * i; // phi 角的增量
//
//		// 计算笛卡尔坐标
//		float x = radiusAtY * std::cos(phi);
//		float z = radiusAtY * std::sin(phi);
//
//		points.push_back({ x * radius, y * radius, z * radius });
//	}
//
//	return points;
//}
//int numPoints = 61;
//float radius = 23.0f;
//std::vector<Vertex> sampleOffsets = sample_light(numPoints - 1, radius); 


//std::vector<Vertex> sampleOffsets = {
//	{-10.0f, -10.0f, -10.0f}, { -10.0f, -10.0f, 10.0f}, { -10.0f, 10.0f, -10.0f},
//	{-10.0f,  10.0f, 10.0f}, { 10.0f,  -10.0f, -10.0f}, { 10.0f,  -10.0f, 10.0f},
//	{10.0f,  10.0f, -10.0f}, { 0.0f,  0.0f, 0.0f}, { 10.0f,  10.0f, 10.0f}
//};

////////最终的
Color ray_trace_with_softshadow(Vertex start, my_3Dvector raydir, int count)
{
	if (count > MAX)//超过次数就停止了，光强为0;
	{
		return Color{ 0,0,0 };
	}
	float mint = INFINITY;//初始正无穷
	Vertex hitpoint;//交点
	my_3Dvector hitnormal;//交点的法相
	int modelindex = -1;//光交到了哪个模型，索引
	int faceindex = -1;
	float bary1, bary2, bary3;//三角形重心的参数，计算法相
	float t = -1.f;

	//先找球，是自己设置的
	bool ballflag = get_ray_sphere_point(start, raydir, ball.center, ball.r, t);
	if (ballflag && t > 0.001f)
	{
		modelindex = -2;//-2标记了球
		mint = t;
	}

	//记录找到的面的信息
	Vertex curface_point1, curface_point2, curface_point3;
	for (int i = 0; i < models.size(); i++)
	{
		if (get_AABB(raydir, start, models[i]->AABB))
		{
			continue;
		}
		for (int j = 0; j < models[i]->face_count; j++)
		{
			if (computeNormal(models[i]->faces[j].points))
			{
				continue;//背面剔除
			}
			//顶点
			Vertex p1 = models[i]->faces[j].points[0];
			Vertex p2 = models[i]->faces[j].points[1];
			Vertex p3 = models[i]->faces[j].points[2];

			// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
			bool flag = get_ray_face_point(start, raydir, p1, p2, p3, t, bary1, bary2, bary3);
			if (flag && t > 0.001f && t < mint)//t不能是出发点
			{
				modelindex = i;
				mint = t;
				faceindex = j;
				//赋值
				curface_point1 = p1;
				curface_point2 = p2;
				curface_point3 = p3;
			}
		}
	}
	//找完了之后
	if (modelindex == -1)//没找到，如果第一次递归，就是到背景，设置白色，不然就是表示强度为0
	{
		return count == 0 ? Color{ 1,1,1 } : Color{ 0,0,0 };
	}
	///////////////////////////////else///////////////////////
	hitpoint = { (raydir * mint).dx + start.x, (raydir * mint).dy + start.y,(raydir * mint).dz + start.z }; //获得交点
	Color cur_ray_color{ 0,0,0 };
	Color reflect_ray_color = { 0,0,0 };//初始为0;
	Color refract_ray_olor = { 0,0,0 };
	//如果找的是球
	if (modelindex == -2)
	{
		hitnormal = { hitpoint.x - ball.center.x,hitpoint.y - ball.center.y ,hitpoint.z - ball.center.z };
		hitnormal.normalized();//归一
		cur_ray_color = gte_cur_color(hitpoint, hitnormal, ball.materialcolor, ball.ka, ball.kd, ball.ks, ball.shininess);
		bool is_ray_inside = false;
		if (raydir.dot(hitnormal) > 0)
		{
			is_ray_inside = true;
			hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
		}
		//反射光的颜色
		if (!is_ray_inside)//在里面的话就不算了，！表示在外面
		{

			my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
			reflectdir.normalized();
			reflect_ray_color = ray_trace_with_softshadow(hitpoint, reflectdir, count + 1) * ball.reflection;//比例设置
		}
		my_3Dvector refractdir;
		float kn = is_ray_inside ? ball.refraction : 1.f / ball.refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace_with_softshadow(hitpoint, refractdir, count + 1) * 0.7;//继续递归 比例设置
		}
		return cur_ray_color + reflect_ray_color + refract_ray_olor;
	}
	//如果是正常的物体
	float shadowrate = 1.f;//chushi 1
	int shadow = 0;
	//对周边采样
	int samplecount = 60;
	if (count == 0) {////只有在第一次的时候找阴影，其他都不找？？？

		std::vector<my_3Dvector> newRaydirs;
		std::vector<Vertex> lightPositions;

		// 对lightposition周围八个点进行采样
		for (const auto& offset : sampleOffsets) {
			// 计算新采样点的方向
			my_3Dvector newRaydir(hitpoint.x - (lightposition.x + offset.x), hitpoint.y - (lightposition.y + offset.y), hitpoint.z - (lightposition.z + offset.z));


			lightPositions.push_back({ lightposition.x + offset.x, lightposition.y + offset.y,lightposition.z + offset.z });
			newRaydirs.push_back(newRaydir);
		}
		for (int r = 0; r < samplecount; r++)
		{
			my_3Dvector newraydir = newRaydirs[r];
			Vertex newlightposition = lightPositions[r];
			double maxt = hitpoint.z - newlightposition.z;
			newraydir.normalized();
			maxt /= newraydir.dz;

			bool notthisfind = true;//biaojizhegguang
	
				for (int i = 0; i < models.size(); i++)
				{
					if (notthisfind)
					{
						if (get_AABB(newraydir, newlightposition, models[i]->AABB))
						{
							continue;
						}

						for (int j = 0; j < models[i]->face_count; j++)
						{
							//顶点
							Vertex p1 = models[i]->faces[j].points[0];
							Vertex p2 = models[i]->faces[j].points[1];
							Vertex p3 = models[i]->faces[j].points[2];

							// 直线上的点// 直线的方向向量// 三角形顶点// 交点参数// 三角形的重心坐标bary
							bool flag = get_ray_face_point(newlightposition, newraydir, p1, p2, p3, t, bary1, bary2, bary3);

							if (flag && t > 0.001f && t < maxt - 0.002f)//防止自遮挡
							{
								//return Color{ 0,0,0 };
								shadow += 1;
								notthisfind = false;
								break;
							}
						}
					}
			}
		}
	}
	//全部都在里面的话就遮挡住了
	if (shadow == samplecount)
	{
		return Color{ 0,0,0 };
	}
	else
	{
		shadowrate = -0.016f * shadow + 0.96;
	}
	//if (shadow == 1)
	//{
	//	shadowrate = 0.8f;
	//}
	//else if (shadow == 2)
	//{
	//	shadowrate = 0.7f;
	//}
	//else if (shadow == 3)
	//{
	//	shadowrate = 0.6f;
	//}
	//else if (shadow == 4)
	//{
	//	shadowrate = 0.6f;
	//}
	//else if (shadow == 5)
	//{
	//	shadowrate = 0.5f;
	//}
	//else if (shadow == 6)
	//{
	//	shadowrate = 0.4f;
	//}
	//else if (shadow == 7)
	//{
	//	shadowrate = 0.3f;
	//}
	//else if (shadow == 8)
	//{
	//	shadowrate = 0.2f;
	//}



	int text1 = models[modelindex]->faces[faceindex].vt[0];//纹理索引和纹理
	int text2 = models[modelindex]->faces[faceindex].vt[1];
	int text3 = models[modelindex]->faces[faceindex].vt[2];
	Texture curface_text1 = models[modelindex]->texcoords[text1];
	Texture curface_text2 = models[modelindex]->texcoords[text2];
	Texture curface_text3 = models[modelindex]->texcoords[text3];

	int in0 = models[modelindex]->faces[faceindex].vn[0];//法相索引和法相
	int in1 = models[modelindex]->faces[faceindex].vn[1];
	int in2 = models[modelindex]->faces[faceindex].vn[2];
	Normal n0 = models[modelindex]->normals[in0];
	Normal n1 = models[modelindex]->normals[in1];
	Normal n2 = models[modelindex]->normals[in2];

	hitnormal = { n0.x * bary1 + n1.x * bary2 + n2.x * bary3,n0.y * bary1 + n1.y * bary2 + n2.y * bary3, n0.z * bary1 + n1.z * bary2 + n2.z * bary3, }; //获得法相
	hitnormal.normalized();//归一

	Color materialcolor = models[modelindex]->materialcolor;
	float ka = models[modelindex]->ka;
	float kd = models[modelindex]->kd;
	float ks = models[modelindex]->ks;
	float shininess = models[modelindex]->shininess;
	//获取当前的颜色
	cur_ray_color = gte_cur_color(hitpoint, hitnormal, materialcolor, ka, kd, ks, shininess);


	//获取当前点的纹理
	Texture cur_texture{ curface_text1.u * bary1 + curface_text2.u * bary2 + curface_text3.u * bary3,curface_text1.v * bary1 + curface_text2.v * bary2 + curface_text3.v * bary3 };
	Color texture_color;
	get_texture_Color(modelindex, cur_texture.u, cur_texture.v, texture_color);
	//加和
	cur_ray_color = cur_ray_color * 0.2 + texture_color*0.9;

	//my_3Dvector newraydir;//反射和折射//////////////
	bool is_ray_inside = false;
	if (raydir.dot(hitnormal) > 0)
	{
		is_ray_inside = true;
		hitnormal = hitnormal * -1;//光在里面的化，点法向量就要相反，才能算折射
	}

	//反射光的颜色
	if (models[modelindex]->reflection > 0 && !is_ray_inside)//在里面的话就不算了，！表示在外面
	{

		my_3Dvector reflectdir = raydir - hitnormal * 2 * raydir.dot(hitnormal);//计算反射光方向
		reflectdir.normalized();
		reflect_ray_color = ray_trace_with_softshadow(hitpoint, reflectdir, count + 1) * models[modelindex]->reflection;//比例设置
	}

	//折射光的颜色
	if (models[modelindex]->refraction > 0)
	{
		my_3Dvector refractdir;
		float kn = is_ray_inside ? models[modelindex]->refraction : 1.f / models[modelindex]->refraction;//光在外面就是kn<1
		bool is_refracte = is_refract_get_dir(raydir, hitnormal, kn, refractdir);
		if (is_refracte)
		{
			refractdir.normalized();//相当于把这个交点堪称眼睛然后发光
			refract_ray_olor = ray_trace_with_softshadow(hitpoint, refractdir, count + 1) * 0.9;//继续递归 比例设置
		}
	}

	return (cur_ray_color + reflect_ray_color + refract_ray_olor) * shadowrate;
}
//

//~~~~~~~~~~~~~~~~~initPBL~~~~~~~~~~~~~~~~~~//
void initPBL()
{
	load_obj("floor.obj", &object1);
	object1.ka = 0.2f, object1.kd = 0.6f; object1.ks = 0.2f, object1.shininess = 10.f, object1.materialcolor = { 1,1,0 }, object1.reflection = 0.17f, object1.refraction = -1.5f;
	models.push_back(&object1);
	string f1 = "floor2.jpg";
	loadTexture(f1);
	perspective_projection_homogeneous_obj(&object1, object1.face_count, 3, nearplane_distance, &Project_object1);
	Project_models.push_back(&Project_object1);

	load_obj("leftwall.obj", &object2);
	object2.ka = 0.2f, object2.kd = 0.3f; object2.ks = 0.2f, object2.shininess = 10.f, object2.materialcolor = { 1,1,0 }, object2.reflection = -0.05f, object2.refraction = -1.5f;
	models.push_back(&object2);
	string f2 = "floor.jpg";
	loadTexture(f2);
	perspective_projection_homogeneous_obj(&object2, object2.face_count, 3, nearplane_distance, &Project_object2);
	Project_models.push_back(&Project_object2);

	load_obj("backwall.obj", &object3);
	object3.ka = 0.3f, object3.kd = 0.3f; object3.ks = 0.4f, object3.shininess = 10.f, object3.materialcolor = { 1,0,1 }, object3.reflection = -0.05f, object3.refraction = -1.5f;
	models.push_back(&object3);
	string f3 = "floor.jpg";
	loadTexture(f3);
	perspective_projection_homogeneous_obj(&object3, object3.face_count, 3, nearplane_distance, &Project_object3);
	Project_models.push_back(&Project_object3);

	load_obj("chair1.obj", &object4);
	object4.ka = 0.2f, object4.kd = 0.3f; object4.ks = 0.5f, object4.shininess = 15.f, object4.materialcolor = { 1,0,1 }, object4.reflection = -0.1f, object4.refraction = -1.5f;
	models.push_back(&object4);
	string f4 = "chair.jpg";
	//string f4 = "wood.jpg";
	loadTexture(f4);
	perspective_projection_homogeneous_obj(&object4, object4.face_count, 3, nearplane_distance, &Project_object4);
	Project_models.push_back(&Project_object4);

	load_obj("chair2.obj", &object5);
	object5.ka = 0.0f, object5.kd = 0.3f; object5.ks = 0.4f, object5.shininess = 15.f, object5.materialcolor = { 1,0,1 }, object5.reflection = -0.65f, object5.refraction = -1.5f;
	models.push_back(&object5);
	string f5 = "chair.jpg";
	//string f5 = "wood.jpg";
	loadTexture(f5);
	perspective_projection_homogeneous_obj(&object5, object5.face_count, 3, nearplane_distance, &Project_object5);
	Project_models.push_back(&Project_object5);

	load_obj("desk.obj", &object6);
	object6.ka = 0.2f, object6.kd = 0.2f; object6.ks = 0.2f, object6.shininess = 12.f, object6.materialcolor = { 1,0,1 }, object6.reflection = -0.2f, object6.refraction = -1.5f;
	models.push_back(&object6);
	string f6 = "floor3.jpg";
	//string f6 = "ch.webp";
	loadTexture(f6);
	perspective_projection_homogeneous_obj(&object6, object6.face_count, 3, nearplane_distance, &Project_object6);
	Project_models.push_back(&Project_object6);

	load_obj("bowl.obj", &object7);
	object7.ka = 0.9f, object7.kd = 0.5f; object7.ks = 0.6f, object7.shininess = 35.f, object7.materialcolor = { 1,0,1 }, object7.reflection = -0.5f, object7.refraction = -1.5f;
	models.push_back(&object7);
	string f7 = "bowl.jpg";
	loadTexture(f7);
	perspective_projection_homogeneous_obj(&object7, object7.face_count, 3, nearplane_distance, &Project_object7);
	Project_models.push_back(&Project_object7);

	load_obj("fridge.obj", &object8);
	object8.ka = 0.2f, object8.kd = 0.5f; object8.ks = 0.2f, object8.shininess = 12.f, object8.materialcolor = { 1,0,1 }, object8.reflection = -0.6f, object8.refraction = -1.5f;
	models.push_back(&object8);
	//string f8 = "wood.jpg";
	string f8 = "fridge.jpg";
	loadTexture(f8);
	perspective_projection_homogeneous_obj(&object8, object8.face_count, 3, nearplane_distance, &Project_object8);
	Project_models.push_back(&Project_object8);

	load_obj("windows.obj", &object9);
	object9.ka = 0.2f, object9.kd = 0.5f; object9.ks = 0.2f, object9.shininess = 12.f, object9.materialcolor = { 1,0,1 }, object9.reflection = -0.2f, object9.refraction = -1.5f;
	models.push_back(&object9);
	string f9 = "chair.jpg";
	loadTexture(f9);
	perspective_projection_homogeneous_obj(&object9, object9.face_count, 3, nearplane_distance, &Project_object9);
	Project_models.push_back(&Project_object9);

	//load_obj("mirror.obj", &object10);
	//object10.ka = 0.2f, object10.kd = 0.5f; object10.ks = 0.5f, object10.shininess = 32.f, object10.materialcolor = { 1,0,1 }, object10.reflection = 0.4f, object10.refraction = -1.5f;
	//models.push_back(&object10);
	//string f10 = "mirror.jpg";
	//loadTexture(f10);
	//perspective_projection_homogeneous_obj(&object10, object9.face_count, 3, nearplane_distance, &Project_object10);
	//Project_models.push_back(&Project_object10);

}
Color allcolors[WINDOW_WIDTH][WINDOW_HEIGHT];
//对阴影区域的像素求平均，low办法实现软阴影
Color setPixelToAverage(int i, int j) {
	float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f;
	int count = 0;
	int judge = 0;
	// 计算周围 4x4 区域的平均值
	for (int di = -2; di <= 2; ++di) {
		for (int dj = -2; dj <= 2; ++dj) {
			int ni = i + di;  // 邻近像素
			int nj = j + dj;  

			// 确保范围
			if (ni >= 0 && ni < WINDOW_WIDTH && nj >= 0 && nj < WINDOW_HEIGHT) {
				if (allcolors[ni][nj].r == 0.0f &&
					allcolors[ni][nj].g == 0.0f &&
					allcolors[ni][nj].b == 0.0f)
					judge++;
				r_sum += allcolors[ni][nj].r;
				g_sum += allcolors[ni][nj].g;
				b_sum += allcolors[ni][nj].b;
				count++;
			}
		}
	}
	Color tempcolor;
	//分层级
	if (judge < 5 && judge > 0)
	{
		tempcolor.r = 0.9f;
		tempcolor.g = 0.9f;
		tempcolor.b = 0.9f;
	}
	else if (judge < 10)
	{
		tempcolor.r = 0.7f;
		tempcolor.g = 0.7f;
		tempcolor.b = 0.7f;
	}
	else if (judge < 15)
	{
		tempcolor.r = 0.5f;
		tempcolor.g = 0.5f;
		tempcolor.b = 0.5f;
	}
	else if (judge < 20)
	{
		tempcolor.r = 0.3f;
		tempcolor.g = 0.3f;
		tempcolor.b = 0.3f;
	}
	else if (judge < 25)
	{
		tempcolor.r = 0.2f;
		tempcolor.g = 0.2f;
		tempcolor.b = 0.2f;
	}
	else
	{
		tempcolor.r = 0.0f;
		tempcolor.g = 0.0f;
		tempcolor.b = 0.0f;
	}
	return tempcolor;
	//if (count == 25) {  // bianyuan busuan

	//}
	//allcolors[i][j].r = r_sum / count;
	//allcolors[i][j].g = g_sum / count;
	//allcolors[i][j].b = b_sum / count;
}

void direct_ray_show()
{
	auto start_time = std::chrono::high_resolution_clock::now();
	Vertex start = viewposition;
	my_3Dvector raydir();
	int count = 0;
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH/2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT/2; j++)
		{
			my_3Dvector raydir(i-start.x,j-start.y,0-start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace(start,raydir,count);
			glColor3f(color_ij.r, color_ij.g, color_ij.b);
			glBegin(GL_POINTS);
			glVertex2i(i,j);
			glEnd();
		}
	}
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void texture_ray_show()
{
	Vertex start = viewposition;
	my_3Dvector raydir();
	int count = 0;
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace_with_texture(start, raydir, count);
			glColor3f(color_ij.r, color_ij.g, color_ij.b);
			glBegin(GL_POINTS);
			glVertex2i(i, j);
			glEnd();
		}
	}
}
void shadow_ray_show()
{
	Vertex start = viewposition;
	my_3Dvector raydir();
	int count = 0;
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace_with_shadow(start, raydir, count);
			glColor3f(color_ij.r, color_ij.g, color_ij.b);
			glBegin(GL_POINTS);
			glVertex2i(i, j);
			glEnd();
		}
	}
}
void shadow_ray_texture_show()
{
	Vertex start = viewposition;
	my_3Dvector raydir();
	int count = 0;
	int perk = WINDOW_WIDTH / 4;
	auto start_time = std::chrono::high_resolution_clock::now();


	for (int k = 0; k < 4; k++)
	{

		for (int i = -WINDOW_WIDTH / 2+k*perk; i < -WINDOW_WIDTH / 2+perk*(k+1);i++)
		{
			for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
			{
				my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
				raydir.normalized();
				int count = 0;
				Color color_ij = ray_trace_with_shadow_texture(start, raydir, count);
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
			}
		}
	}
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			glColor3f(allcolors[i+ WINDOW_WIDTH / 2][j+ WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	// 执行并行代码

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}

int num = 200;
////////多线程加速
void trace_rays(int k, int start_x, int end_x) {
	Vertex start = viewposition;
	for (int i = start_x; i < end_x; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace(start, raydir, count);



			allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
		}
	}
}
void parallel_ray_tracing() {
	auto start_time = std::chrono::high_resolution_clock::now();
	std::vector<std::thread> threads;
	int perk = WINDOW_WIDTH / num;

	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 创建线程
		threads.push_back(std::thread(trace_rays, k, start_x, end_x));
	}


	for (auto& t : threads) {
		t.join();
	}
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}


void trace_rays_texture(int k, int start_x, int end_x) {
	Vertex start = viewposition;
	for (int i = start_x; i < end_x; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace_with_texture(start, raydir, count);

	
			allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
		}
	}
}
void parallel_ray_tracing_texture() {
	auto start_time = std::chrono::high_resolution_clock::now();
	std::vector<std::thread> threads;
	int perk = WINDOW_WIDTH / num;
	
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 创建线程
		threads.push_back(std::thread(trace_rays_texture, k, start_x, end_x));
	}

	
	for (auto& t : threads) {
		t.join();
	}
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}

void trace_rays_shadow(int k, int start_x, int end_x) {
	Vertex start = viewposition;
	for (int i = start_x; i < end_x; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace_with_shadow(start, raydir, count);

			
			allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
		}
	}
}
void parallel_ray_tracing_shadow() {
	auto start_time = std::chrono::high_resolution_clock::now();
	std::vector<std::thread> threads;
	int perk = WINDOW_WIDTH / num;
	
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 创建线程
		threads.push_back(std::thread(trace_rays_shadow, k, start_x, end_x));
	}

	
	for (auto& t : threads) {
		t.join();
	}
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			//if (allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r < 0)
			//{
			//	allcolors[i + WINDOW_WIDTH / 2]
			//}
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}

void trace_rays_shadow_texture(int k, int start_x, int end_x) {
	Vertex start = viewposition;
	for (int i = start_x; i < end_x; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
			raydir.normalized();
			int count = 0;
			Color color_ij = ray_trace_with_shadow_texture(start, raydir, count);

			allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
		}
	}
}
void parallel_ray_tracing_shadow_texture() {
	auto start_time = std::chrono::high_resolution_clock::now();
	std::vector<std::thread> threads;
	int perk = WINDOW_WIDTH / num;
	
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 创建线程
		threads.push_back(std::thread(trace_rays_shadow_texture, k, start_x, end_x));
	}

	
	for (auto& t : threads) {
		t.join();
	}
	//输出
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++)
	{
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++)
		{
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();
	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}


// 线程池
class ThreadPool {
public:
	// 构造函数：创建线程池并初始化工作线程
	ThreadPool(size_t num_threads) : stop(false) {
		for (size_t i = 0; i < num_threads; ++i) {
			workers.emplace_back([this] {
				while (true) {
					std::function<void()> task;
					{
						std::unique_lock<std::mutex> lock(queue_mutex);
						condition.wait(lock, [this] { return stop || !tasks.empty(); });

						if (stop && tasks.empty()) {
							return;
						}

						task = std::move(tasks.front());
						tasks.pop();
					}

					task();
				}
				});
		}
	}

	// 提交任务到线程池
	template <class F>
	void enqueue(F&& f) {
		{
			std::unique_lock<std::mutex> lock(queue_mutex);
			if (stop) {
				throw std::runtime_error("enqueue on stopped ThreadPool");
			}
			tasks.push(std::forward<F>(f));
		}
		condition.notify_one();
	}

	// 停止线程池，等待所有任务完成
	void stop_pool() {
		{
			std::unique_lock<std::mutex> lock(queue_mutex);
			stop = true;
		}
		condition.notify_all();

		for (std::thread& worker : workers) {
			worker.join();
		}
	}

private:
	std::vector<std::thread> workers;
	std::queue<std::function<void()>> tasks;
	std::mutex queue_mutex;
	std::condition_variable condition;
	bool stop;
};
void parallel_ray_tracing_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
					raydir.normalized();
					int count = 0;
					Color color_ij = ray_trace(start, raydir, count);

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void parallel_ray_tracing_texture_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
					raydir.normalized();
					int count = 0;
					Color color_ij = ray_trace_with_texture(start, raydir, count);

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void parallel_ray_tracing_shadow_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
					raydir.normalized();
					int count = 0;
					Color color_ij = ray_trace_with_shadow(start, raydir, count);

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void parallel_ray_tracing_shadow_texture_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);
	
	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
					raydir.normalized();
					int count = 0;
					Color color_ij = ray_trace_with_shadow_texture(start, raydir, count);

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
///////////最终的按3，软阴影和纹理和超采样、、、、
void parallel_ALL_softshadow_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir0(i - start.x, j - start.y, 0 - start.z);
					raydir0.normalized();
					my_3Dvector raydir1(i + 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir1.normalized();
					my_3Dvector raydir2(i - 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir2.normalized();
					my_3Dvector raydir3(i + 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir3.normalized();
					my_3Dvector raydir4(i - 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir4.normalized();
					my_3Dvector raydir5(i - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir5.normalized();
					my_3Dvector raydir6(i - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir6.normalized();
					my_3Dvector raydir7(i + 0.25 - start.x, j - start.y, 0 - start.z);
					raydir7.normalized();
					my_3Dvector raydir8(i - 0.25 - start.x, j - start.y, 0 - start.z);
					raydir8.normalized();

					int count = 0;
					//计算八个方向的颜色
					Color color_ij0 = ray_trace_with_softshadow(start, raydir1, count);
					Color color_ij1 = ray_trace_with_softshadow(start, raydir1, count);
					Color color_ij2 = ray_trace_with_softshadow(start, raydir2, count);
					Color color_ij3 = ray_trace_with_softshadow(start, raydir3, count);
					Color color_ij4 = ray_trace_with_softshadow(start, raydir4, count);
					Color color_ij5 = ray_trace_with_softshadow(start, raydir5, count);
					Color color_ij6 = ray_trace_with_softshadow(start, raydir6, count);
					Color color_ij7 = ray_trace_with_softshadow(start, raydir7, count);
					Color color_ij8 = ray_trace_with_softshadow(start, raydir8, count);
					Color color_ij = (color_ij0 + color_ij1 + color_ij2 + color_ij3 + color_ij4 + color_ij5 + color_ij6 + color_ij7 + color_ij8) / 9;

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}


///每个像素点增加采样数量
void sampletest() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir0(i  - start.x, j  - start.y, 0 - start.z);
					raydir0.normalized();
					my_3Dvector raydir1(i + 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir1.normalized();
					my_3Dvector raydir2(i - 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir2.normalized();
					my_3Dvector raydir3(i + 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir3.normalized();
					my_3Dvector raydir4(i - 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir4.normalized();
					my_3Dvector raydir5(i - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir5.normalized();
					my_3Dvector raydir6(i - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir6.normalized();
					my_3Dvector raydir7(i + 0.25 - start.x, j - start.y, 0 - start.z);
					raydir7.normalized();
					my_3Dvector raydir8(i - 0.25 - start.x, j - start.y, 0 - start.z);
					raydir8.normalized();

					int count = 0;
					//计算八个方向的颜色
					Color color_ij0 = ray_trace(start, raydir1, count);
					Color color_ij1 = ray_trace(start, raydir1, count);
					Color color_ij2 = ray_trace(start, raydir2, count);
					Color color_ij3 = ray_trace(start, raydir3, count);
					Color color_ij4 = ray_trace(start, raydir4, count);
					Color color_ij5 = ray_trace(start, raydir5, count);
					Color color_ij6 = ray_trace(start, raydir6, count);
					Color color_ij7 = ray_trace(start, raydir7, count);
					Color color_ij8 = ray_trace(start, raydir8, count);
					Color color_ij = (color_ij0 + color_ij1 + color_ij2 + color_ij3 + color_ij4 + color_ij5 + color_ij6 + color_ij7 + color_ij8) / 9;

					// 更新
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
void sample_ray_shadow_pool() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir0(i - start.x, j - start.y, 0 - start.z);
					raydir0.normalized();
					my_3Dvector raydir1(i + 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir1.normalized();
					my_3Dvector raydir2(i - 0.25 - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir2.normalized();
					my_3Dvector raydir3(i + 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir3.normalized();
					my_3Dvector raydir4(i - 0.25 - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir4.normalized();
					my_3Dvector raydir5(i - start.x, j + 0.25 - start.y, 0 - start.z);
					raydir5.normalized();
					my_3Dvector raydir6(i - start.x, j - 0.25 - start.y, 0 - start.z);
					raydir6.normalized();
					my_3Dvector raydir7(i + 0.25 - start.x, j - start.y, 0 - start.z);
					raydir7.normalized();
					my_3Dvector raydir8(i - 0.25 - start.x, j - start.y, 0 - start.z);
					raydir8.normalized();

					int count = 0;
					//计算八个方向的颜色
					Color color_ij0 = ray_trace_with_shadow(start, raydir1, count);
					Color color_ij1 = ray_trace_with_shadow(start, raydir1, count);
					Color color_ij2 = ray_trace_with_shadow(start, raydir2, count);
					Color color_ij3 = ray_trace_with_shadow(start, raydir3, count);
					Color color_ij4 = ray_trace_with_shadow(start, raydir4, count);
					Color color_ij5 = ray_trace_with_shadow(start, raydir5, count);
					Color color_ij6 = ray_trace_with_shadow(start, raydir6, count);
					Color color_ij7 = ray_trace_with_shadow(start, raydir7, count);
					Color color_ij8 = ray_trace_with_shadow(start, raydir8, count);
					Color color_ij = (color_ij0 + color_ij1 + color_ij2 + color_ij3 + color_ij4 + color_ij5 + color_ij6 + color_ij7 + color_ij8) / 9;

					// 更新
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}
//软阴影test
void testshadow() {
	auto start_time = std::chrono::high_resolution_clock::now();

	// 创建线程池
	ThreadPool pool(num);

	int perk = WINDOW_WIDTH / num;

	// 将工作分配到线程池中
	for (int k = 0; k < num; k++) {
		int start_x = -WINDOW_WIDTH / 2 + k * perk;
		int end_x = -WINDOW_WIDTH / 2 + perk * (k + 1);

		// 提交任务到线程池
		pool.enqueue([start_x, end_x] {
			Vertex start = viewposition;
			for (int i = start_x; i < end_x; i++) {
				for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
					my_3Dvector raydir(i - start.x, j - start.y, 0 - start.z);
					raydir.normalized();
					int count = 0;
					Color color_ij = ray_trace_with_shadow(start, raydir, count);

					// 更新像素颜色
					allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2] = { color_ij.r, color_ij.g, color_ij.b };
				}
			}
			});
	}

	// 等待线程池中的所有任务完成
	pool.stop_pool();

	// 输出结果
	glBegin(GL_POINTS);
	for (int i = -WINDOW_WIDTH / 2; i < WINDOW_WIDTH / 2; i++) {
		for (int j = -WINDOW_HEIGHT / 2; j < WINDOW_HEIGHT / 2; j++) {
			if (allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r == 0.0f && allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g == 0.0f &&
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b == 0.0f)
			{
				Color temp = setPixelToAverage(i + WINDOW_WIDTH / 2, j + WINDOW_HEIGHT / 2);
				glColor3f(temp.r, temp.g, temp.b);
				glVertex2i(i, j);
				continue;
			}
				
			glColor3f(allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].r, allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].g,
				allcolors[i + WINDOW_WIDTH / 2][j + WINDOW_HEIGHT / 2].b);
			glVertex2i(i, j);
		}
	}
	glEnd();

	auto end_time = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
	std::cout << "Execution time: " << duration.count() << "ms" << std::endl;
}


int test0()
{
	Vertex ray_point{ 0.8f, 0.2f, 0.01f };  // 射线起点
	my_3Dvector raydir{ 0.0f, 0.0f, 1.0f };            // 射线方向
	Vertex p0{ 0.0f, 0.0f, 0.0f };          // 三角形顶点 0
	Vertex p1{ 1.0f, 0.0f, 0.0f };          // 三角形顶点 1
	Vertex p2{ 0.0f, 1.0f, 0.0f };          // 三角形顶点 2

	float t, bary0, bary1, bary2;  // 交点参数和重心坐标
	bool result = get_ray_face_point(ray_point, raydir, p0, p1, p2, t, bary0, bary1, bary2);
	if (result) {
		std::cout << "射线与三角形相交!" << std::endl;
		std::cout << "交点参数 t = " << t << std::endl;
		std::cout << "重心坐标 bary0 = " << bary0 << ", bary1 = " << bary1 << ", bary2 = " << bary2 << std::endl;
	}
	else {
		std::cout << "射线与三角形不相交" << std::endl;
	}
	return 0;
}
//投影方式、modelview方式设置+
void reshape(int w, int h)
{
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);//视口，相当于裁剪压缩
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	if (w <= h)
		glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
			-nearplane_distance, farplane_distance); //相对于视点
	else
		glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height , 0.5 * nearplane_height ,
			-nearplane_distance, farplane_distance);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	//gluLookAt(20, 10, 0, 0, 0, 0, 0, 1, 0);
}

//改变视点reshape
//void reshape(int w, int h)
//{
//	glViewport(0, 0, (GLsizei)w, (GLsizei)h);
//	glMatrixMode(GL_PROJECTION);
//	glLoadIdentity();
//
//	//if (w <= h)
//	//	glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
//	//		-nearplane_distance, farplane_distance); //相对于视点
//	//else
//	//	glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height, 0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height,
//	//		-nearplane_distance, farplane_distance);
//
//	if (w <= h)
//		glFrustum(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
//			nearplane_distance, farplane_distance); //相对于视点
//	else
//		glFrustum(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height, 0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height,
//			nearplane_distance, farplane_distance);
//
//
//	glMatrixMode(GL_MODELVIEW);
//	glLoadIdentity();
//
//	gluLookAt(200, 20, 200, 0, 0, 0, 0, 1, 0);
//}

//绘制内容
void display(void)
{
	glClearColor(1.f, 1.f, 1.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	draw_coordinate(); //绘制坐标系
	glColor3f(157.0 / 256, 195.0 / 256, 230.0 / 256);

	glBegin(GL_POINTS);
			DDA(-WINDOW_WIDTH/2, -WINDOW_HEIGHT/2,WINDOW_WIDTH/2, -WINDOW_HEIGHT /2);
			DDA(WINDOW_WIDTH / 2, -WINDOW_HEIGHT/2, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
			DDA(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, -WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
			DDA(-WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2, -WINDOW_WIDTH / 2, -WINDOW_HEIGHT / 2);
	
	glEnd();
	glColor3f(0,0,0);
	if (judgeq < 0)
	{
		for (int i = 0; i < models.size(); i++)
		{
			trans_view(*models[i]);
		}
		
	}

	//sampletest();
	//sample_ray_shadow_pool(); 
	//parallel_ray_tracing_shadow_pool_softshadow();
	//要移动的话要重新投影
	if (judge4 < 1)
	{
		//for (int i = 0;i < models.size();i++)
		//{

		//	my_traslate_homogeneous_obj(*models[i], -10, 0, 0);
		//	xz__my_traslate_homogeneous_obj(3.14 / 180 * 45, 'y', *models[i]);
		//}
		//judge4 = -judge4;
	}
	if (judge6 < 1)
	{
		//for (int i = 0;i < models.size();i++)
		//{
		//	xz__my_traslate_homogeneous_obj(-3.14 / 180 * 45, 'y', *models[i]);
		//	my_traslate_homogeneous_obj(*models[i], 10, 0, 0);
		//	
		//}
		//judge6 = -judge6;
	}
	perspective_projection_homogeneous_obj(&object1, object1.face_count, 3, nearplane_distance, &Project_object1);
	perspective_projection_homogeneous_obj(&object2, object2.face_count, 3, nearplane_distance, &Project_object2);
	perspective_projection_homogeneous_obj(&object3, object3.face_count, 3, nearplane_distance, &Project_object3);
	perspective_projection_homogeneous_obj(&object4, object4.face_count, 3, nearplane_distance, &Project_object4);
	perspective_projection_homogeneous_obj(&object5, object5.face_count, 3, nearplane_distance, &Project_object5);
	perspective_projection_homogeneous_obj(&object6, object6.face_count, 3, nearplane_distance, &Project_object6);
	perspective_projection_homogeneous_obj(&object7, object7.face_count, 3, nearplane_distance, &Project_object7);
	perspective_projection_homogeneous_obj(&object8, object8.face_count, 3, nearplane_distance, &Project_object8);
	perspective_projection_homogeneous_obj(&object9, object9.face_count, 3, nearplane_distance, &Project_object9);
	perspective_projection_homogeneous_obj(&object10, object10.face_count, 3, nearplane_distance, &Project_object10);
	
	//perspective_projection_homogeneous_obj(&object2, object2.face_count, 3, nearplane_distance, &Project_object2);
	//ortho_projection_homogeneous(Box, 2, 6, 4,ortho_Box);
	//glBegin(GL_POINTS);
	//for (int i = 0; i < 2; i++)
	//{
	//	for (int j = 0; j < 6; j++)
	//	{
	//		DDA(ortho_Box[i].faces[j].points[0].x, ortho_Box[i].faces[j].points[0].y, ortho_Box[i].faces[j].points[1].x, ortho_Box[i].faces[j].points[1].y);
	//		DDA(ortho_Box[i].faces[j].points[1].x, ortho_Box[i].faces[j].points[1].y, ortho_Box[i].faces[j].points[2].x, ortho_Box[i].faces[j].points[2].y);
	//		DDA(ortho_Box[i].faces[j].points[2].x, ortho_Box[i].faces[j].points[2].y, ortho_Box[i].faces[j].points[3].x, ortho_Box[i].faces[j].points[3].y);
	//		DDA(ortho_Box[i].faces[j].points[0].x, ortho_Box[i].faces[j].points[0].y, ortho_Box[i].faces[j].points[3].x, ortho_Box[i].faces[j].points[3].y);
	//	}
	//}
	//glEnd();
	//perspective_projection_homogeneous(Box, 2, 6, 4, nearplane_distance,Project_Box);
	//if (judgex > 0) {
	//	glBegin(GL_POINTS);
	//	for (int i = 0; i < 2; i++)
	//	{
	//		for (int j = 0; j < 6; j++)
	//		{
	//			DDA(Project_Box[i].faces[j].points[0].x, Project_Box[i].faces[j].points[0].y, Project_Box[i].faces[j].points[1].x, Project_Box[i].faces[j].points[1].y);
	//			DDA(Project_Box[i].faces[j].points[1].x, Project_Box[i].faces[j].points[1].y, Project_Box[i].faces[j].points[2].x, Project_Box[i].faces[j].points[2].y);
	//			DDA(Project_Box[i].faces[j].points[2].x, Project_Box[i].faces[j].points[2].y, Project_Box[i].faces[j].points[3].x, Project_Box[i].faces[j].points[3].y);
	//			DDA(Project_Box[i].faces[j].points[3].x, Project_Box[i].faces[j].points[3].y, Project_Box[i].faces[j].points[0].x, Project_Box[i].faces[j].points[0].y);
	//		}
	//	}
	//	glEnd();
	//}
	//direct_ray_show();
	////第一个物体
	// 
	//perspective_projection_homogeneous_obj(&object1, object1.face_count, 3, nearplane_distance, &Project_object1);
	//trans_view_to_light(object1, changeobject1);//////////////转换后的坐标可以直接画出来
	//perspective_projection_homogeneous_obj(&changeobject1, object1.face_count, 3, nearplane_distance, &Project_changeobject1);
	//if (judgex > 0 && shadow>0 && judge5>0 && judge7 > 0 && judge8 > 0 && judge9 > 0)
	//{
	//	glBegin(GL_POINTS);
	//		for (int j = 0; j < object1.face_count; j++)
	//		{
	//			DDA(Project_object1.faces[j].points[0].x, Project_object1.faces[j].points[0].y, Project_object1.faces[j].points[1].x, Project_object1.faces[j].points[1].y);
	//			DDA(Project_object1.faces[j].points[1].x, Project_object1.faces[j].points[1].y, Project_object1.faces[j].points[2].x, Project_object1.faces[j].points[2].y);
	//			DDA(Project_object1.faces[j].points[2].x, Project_object1.faces[j].points[2].y, Project_object1.faces[j].points[0].x, Project_object1.faces[j].points[0].y);
	//			//DDA(Project_changeobject1.faces[j].points[0].x, Project_changeobject1.faces[j].points[0].y,
	//			//	Project_changeobject1.faces[j].points[1].x, Project_changeobject1.faces[j].points[1].y);
	//			//DDA(Project_changeobject1.faces[j].points[1].x, Project_changeobject1.faces[j].points[1].y,
	//			//	Project_changeobject1.faces[j].points[2].x, Project_changeobject1.faces[j].points[2].y);
	//			//DDA(Project_changeobject1.faces[j].points[2].x, Project_changeobject1.faces[j].points[2].y,
	//			//	Project_changeobject1.faces[j].points[0].x, Project_changeobject1.faces[j].points[0].y);
	//		}
	//	glEnd();
	//}
	////第二个物体
	//perspective_projection_homogeneous_obj(&object2, object2.face_count, 3, nearplane_distance, &Project_object2);
	//if (judgex > 0&&shadow>0)
	//{
	//	glBegin(GL_POINTS);
	//	for (int j = 0; j < object2.face_count; j++)
	//	{
	//		DDA(Project_object2.faces[j].points[0].x, Project_object2.faces[j].points[0].y, Project_object2.faces[j].points[1].x, Project_object2.faces[j].points[1].y);
	//		DDA(Project_object2.faces[j].points[1].x, Project_object2.faces[j].points[1].y, Project_object2.faces[j].points[2].x, Project_object2.faces[j].points[2].y);
	//		DDA(Project_object2.faces[j].points[2].x, Project_object2.faces[j].points[2].y, Project_object2.faces[j].points[0].x, Project_object2.faces[j].points[0].y);
	//	}
	//	glEnd();
	//}
	if (judge3 < 1)
	{
	/*	parallel_ALL_softshadow_pool();*/
	}
	if (judgex < 0)
	{
		//zbuffer(Box, 2, 6);
		//Zzbuffer(Box, 2, 6, 4);//只能用透视投影的填充
		//Zzbuffer(object, 1, face_count, 3);
		//Zzbufferlight(object1, object1.face_count, 3, Project_object1);
		//Zzbufferlight(object2, object2.face_count, 3, Project_object2);
		lightshadow(object1, object1.face_count, 3, Project_object1);
		//direct_ray_show();
		//shadow_ray_texture_show();
		//parallel_ray_tracing_shadow_texturenew();
	}
	if (shadow < 0)
	{
		//texture_ray_show();
		//shadow_ray_texture_show();
		direct_ray_show();
		//parallel_ray_tracing_shadow_texture();
		//parallel_ray_tracing_shadow();
	}
	if (judge5 < 1) {
		//parallel_ray_tracing_pool();
		////judge5 = -judge5;
	}
	else if (judge7 < 1) {
		//parallel_ray_tracing_texture_pool();
		////judge7 = -judge7;
	}
	else if (judge8 < 1) {
		//parallel_ray_tracing_shadow_pool(); //线程池，最快的
		////judge8 = -judge8;
	}
	else if (judge9 < 1) {
		parallel_ray_tracing_shadow_texture();//实时光线追踪渲染
		//parallel_ray_tracing_shadow_texture_pool();//线程池，最快的
		//judge9 = -judge9;
	}
	if (t < 1)
	{
		PBLclip();
	}
	if (i < 1) {
		PBLzbuffandlight();
	}
	if (u < 1) {
		PBLall();
	}
	////////////////贝塞尔曲线曲面，b样条曲线曲面//////////////////////////
	// 
	//std::vector<my_3D_point_coord> control_points = {
	//{0.0f, 0.0f, 0.0f},  // P0
	//{100.0f, 200.0f, 0.0f},  // P1
	//{300.0f, 003.0f, 0.0f},  // P2
	//{400.0f, 0.0f, 0.0f}   // P3
	//	};
	//DrawBezierCurve(control_points);
	//Draw_B3curves(control_points);
	//std::vector<std::vector<my_3D_point_coord>> control_points = {
	//	{ {0.0, 0.0 - 200.0, 0.0}, {100.0, 200.0 - 200.0, 0.0}, {200.0, 200.0 - 200.0, 100.0}, {300.0, 0.0 - 200.0, 0.0} },
	//	{ {0.0, 100.0 - 200.0, 0.0}, {100.0, 300.0 - 200.0, 0.0}, {200.0, 300.0 - 200.0, 100.0}, {300.0, 100.0 - 200.0, 0.0} },
	//	{ {0.0, 200.0 - 200.0, 0.0}, {100.0, 400.0 - 200.0, 0.0}, {200.0, 400.0 - 200.0, 100.0}, {300.0, 200.0 - 200.0, 0.0} },
	//	{ {0.0, 300.0 - 200.0, 0.0}, {100.0, 500.0 - 200.0, 0.0}, {200.0, 500.0 - 200.0, 100.0}, {300.0, 300.0 - 200.0, 0.0} }
	//};
	// 	std::vector<std::vector<my_3D_point_coord>> control_points = {
	//	{ {0.0, 40, 0.0}, {0, 0, 0}, {0, 0, 30}, {0, 0, 60} },
	//	{ {20.0, 40, -4.0}, {20, 5, 0}, {20, 3, 30}, {20, 0, 60} },
	//	{ {40.0, 40, 0.0}, {40, 0, 0}, {40, 6, 30}, {40, 0, 60.0} },
	//	{ {60.0, 40, 0.0}, {60, 0, 0}, {60, 0, 30}, {60.0, 0.0, 60.0}}
	//};
	//DrawBezierSurface(control_points);
	//Draw_B3Surface(control_points);
	//glBegin(GL_POINTS);
	//for (int vindex = 0; vindex < clipping_polygon_point_count; vindex++)
	//{
	//	int start_p_index = vindex % clipping_polygon_point_count;
	//	int end_p_index = (vindex + 1) % clipping_polygon_point_count;
	//	DDA(clipping_polygon[start_p_index].x, clipping_polygon[start_p_index].y, clipping_polygon[end_p_index].x, clipping_polygon[end_p_index].y);
	//}
	//glEnd();
	//glColor3f(0.0f, 0.0f, 0.0f);
	//glBegin(GL_POINTS);
	//for (int vindex = 0; vindex < subject_polygon_point_count; vindex++)
	//{
	//	int start_p_index = vindex % subject_polygon_point_count;
	//	int end_p_index = (vindex + 1) % subject_polygon_point_count;
	//	DDA(subject_polygon[start_p_index].x, subject_polygon[start_p_index].y, subject_polygon[end_p_index].x, subject_polygon[end_p_index].y);
	//}
	//glEnd();
	//intersection_between_polygons(clipping_polygon, subject_polygon);
	//weiler_athenton(newclipping_polygon, newsubject_polygon);
	//fillPolygon();
	//testFilling();
	//delete[] cur_intersections;
	//printf("newclip\n");
	//for (int t = 0; t < 7+ intersection_count+1; t++)
	//{
	//	printf("\n%f %f %f  flag%d", newclipping_polygon[t].x, newclipping_polygon[t].y, newclipping_polygon[t].z, newclipping_polygon[t].flag);
	//}
	//printf("\n");
	//printf("newsub\n");
	//for (int t = 0; t < 6+ intersection_count+1; t++)
	//{
	//	printf("\n%f %f %f   flag%d", newsubject_polygon[t].x, newsubject_polygon[t].y, newsubject_polygon[t].z, newsubject_polygon[t].flag);
	//}
	//for (int t = 0; t < subject_polygon_point_count; t++)
	//{
	//	printf("\n sub pos %d ", subject_polygon[t].pos);
	//}
	//printf("\n");
	//for (int t = 0; t < intersection_count; t++)
	//{
	//	printf("\n交点总数组%f %f %f newsub索引%d", cur_intersections[t].intersection_point.x, cur_intersections[t].intersection_point.y, cur_intersections[t].intersection_point.z, cur_intersections[t].subject_index);
	//}
	//for (int t = 0; t < intersection_count; t++)
	//{
	//	printf("\n交点entry %d  索引%d newclip索引%d ", cur_intersections[t].is_entry, findindex(cur_intersections[t].intersection_point), cur_intersections[t].clip_index );
	//}
	////printf("\n%d", determine_point_edge_position(clipping_polygon[0], clipping_polygon[6], subject_polygon[1]));
	//printf("\n onjude %d", onjudge(clipping_polygon[5], clipping_polygon[6], cur_intersections[3].intersection_point));
	//printf("\n onjude %d", onjudge(clipping_polygon[5], clipping_polygon[6], cur_intersections[2].intersection_point));
	//intersection_count = 0;
	//vertex_count = 0;
	//normal_count = 0;
	//texcoord_count = 0;
	//face_count = 0;

	//if (judge0 > 0) {
	//	int width = 800, height = 600; 
	//	unsigned char* pixels = new unsigned char[3 * width * height]; 
	//	
	//	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);
	//	// 翻转 Y 轴,OpenGL 的帧缓冲从左下角开始，而图像格式通常从左上角开始
	//	unsigned char* flippedPixels = new unsigned char[3 * width * height];
	//	for (int y = 0; y < height; ++y) {
	//		for (int x = 0; x < width; ++x) {
	//			flippedPixels[3 * ((height - y - 1) * width + x) + 0] = pixels[3 * (y * width + x) + 0]; // R
	//			flippedPixels[3 * ((height - y - 1) * width + x) + 1] = pixels[3 * (y * width + x) + 1]; // G
	//			flippedPixels[3 * ((height - y - 1) * width + x) + 2] = pixels[3 * (y * width + x) + 2]; // B
	//		}
	//	}
	//	////保存为 PNG 文件
	//	stbi_write_png("output_image.png", width, height, 3, flippedPixels, width * 3);

	//	
	//	delete[] pixels;
	//	delete[] flippedPixels;
	//}
	glutSwapBuffers();
}

//键盘交互事件
void keyboard(unsigned char key, int x, int y)
{

	switch (key)
	{
	case '0':
	{
		lightposition = trans_light_pos(lightposition);
		glutPostRedisplay();
		break;
	}
	case '1':	
	{
		/////// 绕x转物体1

		
		my_traslate_homogeneous_obj(object7, -8, 15, -180);
		xz__my_traslate_homogeneous_obj(3.14 / 180 * 45, 'x', object7);
		my_traslate_homogeneous_obj(object7, 8, -15, 180);
		/////// 绕x转物体2
		//xz__my_traslate_homogeneous_obj(3.14 / 180 * 5, 'x', object2);
		glutPostRedisplay();
		break;
	}
	case '2':
	{
		///////绕y转物体1
		my_traslate_homogeneous_obj(object7, -8, 15, -180);
		xz__my_traslate_homogeneous_obj(3.14 / 180 * 45, 'y', object7);
		my_traslate_homogeneous_obj(object7, 8, -15, 180);
		///////绕y转物体2
		//xz__my_traslate_homogeneous_obj(3.14 / 180 * 5, 'y', object2);
		glutPostRedisplay();
		break;
	}
	case '3':
	{
		judge3 = -judge3;
		glutPostRedisplay();
		break;
	}
	case '4':
	{
		judge4 = -judge4;
		glutPostRedisplay();
		break;
	}
	case '6':
	{
		judge6 = -judge6;
		glutPostRedisplay();
		break;
	}
	case '5':
	{
		judge5 = -judge5;
		glutPostRedisplay();
		break;
	}
	case '7':
	{
		judge7 = -judge7;
		glutPostRedisplay();
		break;
	}
	case '8':
	{
		judge8 = -judge8;
		glutPostRedisplay();
		break;
	}
	case '9':
	{
		judge9 = -judge9;
		glutPostRedisplay();
		break;
	}
	
	case '+':
	{
		ambient = ambient + p;
		Ambient = Ambient + perAmbient ;
		glutPostRedisplay();
		break;
	}
	case '-':
	{
		ambient = ambient - p;
		Ambient = Ambient - perAmbient;
		glutPostRedisplay();
		break;
	}
	case '*':
	{

		Light = Light + perLight;
		light = light + p;
		glutPostRedisplay();
		break;
	}
	case '/':
	{

		Light = Light - perLight;
		light = light - p;
		glutPostRedisplay();
		break;
	}
	case 't':
	case 'T':
	{
		t = -t;
		glutPostRedisplay();
		break;
	}
	case 'u':
	case 'U':
	{
		u = -u;
		glutPostRedisplay();
		break;
	}
	case 'q':
	case 'Q':
	{
		judgeq = -judgeq;
		glutPostRedisplay();
		break;
	}
	case 'e':
	case 'E':
	{
		judgee = -judgee;
		glutPostRedisplay();
		break;
	}
	case 'i':
	case 'I':
	{
		i = -i;
		glutPostRedisplay();
		break;
	}
	case 'w':
	case 'W':
	{//
	
		my_traslate_homogeneous_obj(object7, 0, 10, 0);
		//my_traslate_homogeneous_obj(object2, 0, 0, 5);
		//my_traslate_homogeneous_obj(object3, 0, 0, 5);
		//my_traslate_homogeneous_obj(object4, 0, 0, 5);
		//my_traslate_homogeneous_obj(object5, 0, 0, 5);
		//my_traslate_homogeneous_obj(object6, 0, 0, 5);
		//my_traslate_homogeneous_obj(object7, 0, 0, 5);
		//my_traslate_homogeneous_obj(object8, 0, 0, 5);
		//my_traslate_homogeneous_obj(object9, 0, 0, 5);
		//my_traslate_homogeneous_obj(object10, 0, 0, 5);
		//for (int i = 0; i < 2; i++)
		//{
		//	for (int j = 0; j < 6; j++)
		//	{
		//		my_traslate_homogeneous(Box[i].faces[j].points, 4, 0, 10, 0);
		//	}
		//}

		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, 3, 0);//向Y轴正方向移动1个单元		
		glutPostRedisplay();
		break;
	}
	case 's':
	case 'S':
	{
		my_traslate_homogeneous_obj(object7, 0, -10, 0);
		//my_traslate_homogeneous_obj(object2, 0, -5, 0);

		//for (int i = 0; i < 2; i++)
		//{
		//	for (int j = 0; j < 6; j++)
		//	{
		//		my_traslate_homogeneous(Box[i].faces[j].points, 4, 0, -10, 0);
		//	}
		//}
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, -3, 0);//向Y轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'a':
	case 'A':
	{
		my_traslate_homogeneous_obj(object7, -10, 0, 0);
		//my_traslate_homogeneous_obj(object2, -5, 0, 0);

	/*	for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				my_traslate_homogeneous(Box[i].faces[j].points, 4, -10, 0, 0);
			}
		}*/
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, -3, 0, 0);//向X轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'd':
	case 'D':
	{
		my_traslate_homogeneous_obj(object7, 10, 0, 0);
		//my_traslate_homogeneous_obj(object2, 5, 0, 0);

		//for (int i = 0; i < 2; i++)
		//{
		//	for (int j = 0; j < 6; j++)
		//	{
		//		my_traslate_homogeneous(Box[i].faces[j].points, 4, 10, 0, 0);
		//	}
		//}
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 3, 0, 0); //向X轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'x':
	case 'X':
	{
		judgex = -judgex;
		glutPostRedisplay();
		break;
	}
	case 'z':
	case 'Z':
	{
		judgez = -judgez;
		glutPostRedisplay();
		break;
	}
	case 'c':
	case 'C':
	{
		my_traslate_homogeneous_obj(object7, 0, 0, -30);
		//my_traslate_homogeneous_obj(object2, 0, 0, -10);
		glutPostRedisplay();
		break;
	}
	case 'v':
	case 'V':
	{
		my_traslate_homogeneous_obj(object7, 0, 0, 30);
		
		//my_traslate_homogeneous_obj(object2, 0, 0, 5);
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 3, 0, 0); //向X轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'p':
	case 'P':
	{
		shadow = -shadow;
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 3, 0, 0); //向X轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	//case 'n':
	//case 'N':
	//{
	//	my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, 0, 1); //向z轴正方向移动1个单元
	//	glutPostRedisplay();
	//	break;
	//}
	//case 'f':
	//case 'F':
	//{
	//	my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, 0, -1); //向z轴负方向移动1个单元
	//	glutPostRedisplay();
	//	break;
	//}
	case 27:
		exit(0);
		break;
	}
}

//void cs()
//{
//	intersection_count = 0;
//	delete[] cur_intersections;
//	delete[] newclipping_polygon;
//	delete[] newsubject_polygon;
//	cur_intersections = new struct iPoint[30];
//	newclipping_polygon = new my_homogeneous_point[30];
//	newsubject_polygon = new my_homogeneous_point[30];
//}


void mouse(int button, int state, int x, int y)
{
	switch (button)
	{
	case GLUT_LEFT_BUTTON:
		if (state == GLUT_DOWN)
		{
			//for (int i = 0; i < 2; i++)
			//{
			//	for (int j = 0; j < 6; j++)
			//	{
			//		
			//		xz_my_traslate_homogeneous(Box[i].faces[j].points, 4, 3.14 / 180 * 15, 'x');
			//	
			//	}
			//}
		
			xz__my_traslate_homogeneous_obj(3.14 / 180 * 90, 'x', object1);
			//xz__my_traslate_homogeneous_obj(3.14 / 180 * 90, 'x', object2);
			reshape(nearplane_width, nearplane_height);
			glutPostRedisplay();
		}
		break;
	case GLUT_MIDDLE_BUTTON:
		if (state == GLUT_DOWN)
		{
			reshape(nearplane_width, nearplane_height);
			glutPostRedisplay();
		}
		break;
	case GLUT_RIGHT_BUTTON:
		if (state == GLUT_DOWN)
		{
			//for (int i = 0; i < 2; i++)
			//{
			//	for (int j = 0; j < 6; j++)
			//	{

			//		xz_my_traslate_homogeneous(Box[i].faces[j].points, 4, 3.14 / 180 * 15, 'y');

			//	}
			//}
				xz__my_traslate_homogeneous_obj( 3.14 / 180 * 90, 'y', object1);
				//xz__my_traslate_homogeneous_obj(3.14 / 180 * 90, 'y', object2);
			reshape(nearplane_width, nearplane_height);
			glutPostRedisplay();
		}
		break;
	default:
		break;
	}
}


//主调函数
int main(int argc, char** argv)
{
	//int nThreads = omp_get_num_procs();
	//cout << nThreads;
	//test0();

	//int dev = 0;
	//cudaDeviceProp devProp;
	//CHECK(cudaGetDeviceProperties(&devProp, dev));
	//std::cout << "使用GPU device " << dev << ": " << devProp.name << std::endl;
	//std::cout << "SM的数量：" << devProp.multiProcessorCount << std::endl;
	//std::cout << "每个线程块的共享内存大小：" << devProp.sharedMemPerBlock / 1024.0 << " KB" << std::endl;
	//std::cout << "每个线程块的最大线程数：" << devProp.maxThreadsPerBlock << std::endl;
	//std::cout << "每个EM的最大线程数：" << devProp.maxThreadsPerMultiProcessor << std::endl;
	//std::cout << "每个SM的最大线程束数：" << devProp.maxThreadsPerMultiProcessor / 32 << std::endl;

	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(nearplane_width, nearplane_height);
	glutInitWindowPosition(200, 200);
	glutCreateWindow("第1组_期末大作业");

	initPBL();

	init();
	glutReshapeFunc(reshape);
	glutDisplayFunc(display);


	//cs();
	glutKeyboardFunc(keyboard);

	//int width = 800, height = 600;  // 渲染区域的宽度和高度
	//unsigned char* pixels = new unsigned char[3 * width * height]; // 3个通道(RGB)
	//// 2. 从帧缓冲中读取像素数据
	//glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);
	//// 3. 翻转 Y 轴，因为 OpenGL 的帧缓冲从左下角开始，而图像格式通常从左上角开始
	//unsigned char* flippedPixels = new unsigned char[3 * width * height];
	//for (int y = 0; y < height; ++y) {
	//	for (int x = 0; x < width; ++x) {
	//		flippedPixels[3 * ((height - y - 1) * width + x) + 0] = pixels[3 * (y * width + x) + 0]; // R
	//		flippedPixels[3 * ((height - y - 1) * width + x) + 1] = pixels[3 * (y * width + x) + 1]; // G
	//		flippedPixels[3 * ((height - y - 1) * width + x) + 2] = pixels[3 * (y * width + x) + 2]; // B
	//	}
	//}
	//// 4. 使用 stb_image_write 将像素数据保存为 PNG 文件
	//stbi_write_png("C:\\Users\\khenry\\Desktop\\output_image.png", width, height, 3, flippedPixels, width * 3);

	//// 5. 清理内存
	//delete[] pixels;
	//delete[] flippedPixels;

	glutMouseFunc(mouse);
	glutMainLoop();


	freeTextures();  // 在这里释放纹理数据

	return 0;
}


