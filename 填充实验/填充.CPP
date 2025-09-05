//按一下x是裁剪，剔除，消隐，按一下z是填充buff，鼠标左右键控制旋转,WASD移动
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
//#include "My_3DVector5.0.h"

//#include "My_3DVector.h"
#define EPSILON 1e-3
#define WINDOW_HEIGHT 200
#define WINDOW_WIDTH 250
int judgex = 1;
int judgez = 1;
int Allcount = 0;

int nearplane_width = 600; //视景体宽度
int nearplane_height = 600; //视景体高度
int nearplane_distance = 300; //视景体近平面与视点距离
int farplane_distance = nearplane_distance + 300; //视景体远平面与视点距离

// 线框选色
int colorR = 255, colorG = 128, colorB = 0;

// 模拟RGB帧缓冲区
float Spixels[WINDOW_WIDTH][WINDOW_HEIGHT * 3];

// 模拟z缓冲区
//float Szbuffer[WINDOW_WIDTH];
double Szbuffer[WINDOW_WIDTH][WINDOW_HEIGHT];
//空间位置
enum relative_position
{
	inside_on,
	outside
};

//齐次坐标下的点
struct my_homogeneous_point
{
	double x;
	double y;
	double z;
	double ratio;
	//int flag = -1;
	//int subi = -1;
	//int clipi = -1;

	enum relative_position pos = relative_position::inside_on;
};

struct iPoint {
	my_homogeneous_point intersection_point; // 交点坐标
	int clip_index = 0; // 在裁剪多边形中的下标
	int subject_index = 0; // 在被裁剪多边形中的下标
	bool visited = false; // 是否已经访问过
	bool is_entry = false; // 是否为入点
};

struct Color
{
	int r;
	int g;
	int b;
};
// 最大数组大小
#define MAX_VERTICES 100000
#define MAX_NORMALS 100000
#define MAX_TEXCOORDS 100000
#define MAX_FACES 100000
typedef struct Vertex {
	double x, y, z;
	double ratio = 1;
} Vertex;
typedef struct normal {
	double x, y, z;
} Normal;

typedef struct Texture {
	double u, v;
} Texture;

// 定义结构来存储面的信息（每个面包含顶点、纹理坐标、法向量的索引）
typedef struct {
	my_homogeneous_point points[4];
	Color color;
	int v[3]; // 顶点索引
	int vt[3]; // 纹理坐标索引
	int vn[3]; // 法向量索引
} face;

typedef struct Body
{
	face faces[MAX_FACES];
} Body;
my_homogeneous_point vertices[MAX_VERTICES];
Normal normals[MAX_NORMALS];
Texture texcoords[MAX_TEXCOORDS];

//定义向量
class My_3Dvector
{
public:
	float dx;
	float dy;
	float dz;
	float len;
public:
	My_3Dvector() {}

	My_3Dvector(float x, float y, float z)
	{
		dx = x;
		dy = y;
		dz = z;

		len = sqrtf(powf(dx, 2) + powf(dy, 2) + powf(dz, 2));
	}

	//start点指向end点的向量
	My_3Dvector(my_homogeneous_point start, my_homogeneous_point end)
	{
		dx = end.x - start.x;
		dy = end.y - start.y;
		dz = end.z - start.z;

		len = sqrtf(powf(dx, 2) + powf(dy, 2) + powf(dz, 2));
	}

	//叉乘 this X input_vector
	My_3Dvector cross_multiply(My_3Dvector input_vector)
	{
		float new_dx = dy * input_vector.dz - dz * input_vector.dy;
		float new_dy = dz * input_vector.dx - dx * input_vector.dz;
		float new_dz = dx * input_vector.dy - dy * input_vector.dx;
		return  My_3Dvector(new_dx, new_dy, new_dz);
	}

	//点乘 this * input_vector
	float dot_multiply(My_3Dvector input_vector)
	{
		return dx * input_vector.dx + dy * input_vector.dy + dz * input_vector.dz;
	}
};

//裁剪多边形顶点坐标
//每条边都是直线
#define clipping_polygon_point_count 4//窗口
#define subject_polygon_point_count 6//tu xing
struct my_homogeneous_point clipping_polygon[clipping_polygon_point_count];
struct my_homogeneous_point subject_polygon[subject_polygon_point_count];
struct my_homogeneous_point* newclipping_polygon = new my_homogeneous_point[30];
struct my_homogeneous_point* newsubject_polygon = new my_homogeneous_point[30];
//std::vector<tuple<double,double,double>> clipped_face;// 全局变量存储单个面的点，每次运行后在函数中clear
std::vector<my_homogeneous_point> clipped_face;
// 定义结构体来存储顶点、法向量和纹理坐标

//typedef struct {
//    double x, y, z, ratio;
//} my_homogeneous_point;


//// 定义数组和计数器
//
//Vertex vertices[MAX_VERTICES];
//Normal normals[MAX_NORMALS];
//Texture texcoords[MAX_TEXCOORDS];
//face faces[MAX_FACES];

Body object[1];
Body Project_object[1];
Body ortho_object[1];
int vertex_count = 0, normal_count = 0, texcoord_count = 0, face_count = 0;

Body Box[2];
Body Project_Box[2];//存储投影矩阵
Body ortho_Box[2];

//存储多边形交点
struct iPoint* cur_intersections = new struct iPoint[30];
int intersection_count = 0;




void DDA(int x0, int y0, int x1, int y1)
{
	double dx = x1 - x0;
	double dy = y1 - y0;
	double xf = x0;
	double yf = y0;
	if (dx != 0)
	{
		double k = dy / dx;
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
			double k = dx / dy;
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
		double k = 0;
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
	clipping_polygon[0].x = 0;
	clipping_polygon[0].y = 0;
	clipping_polygon[0].z = 0;
	clipping_polygon[0].ratio = 1;

	clipping_polygon[1].x = 250;
	clipping_polygon[1].y = 0;
	clipping_polygon[1].z = 0;
	clipping_polygon[1].ratio = 1;

	clipping_polygon[2].x = 250;
	clipping_polygon[2].y = 200;
	clipping_polygon[2].z = 0;
	clipping_polygon[2].ratio = 1;

	clipping_polygon[3].x = 0;
	clipping_polygon[3].y = 200;
	clipping_polygon[3].z = 0;
	clipping_polygon[3].ratio = 1;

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
	glBegin(GL_LINES);
	glColor3f(1.0, 0.0, 0.0); //红色x轴
	glVertex3f(nearplane_width, 0.0, 0.0);
	glVertex3f(-nearplane_width, 0.0, 0.0);

	glColor3f(0.0, 1.0, 0.0);//绿色y轴
	glVertex3f(0.0, nearplane_height, 0.0);
	glVertex3f(0.0, -nearplane_height, 0.0);
	glEnd();
}

//

// 解析顶点数据并存储到 object
void parse_vertex(char* line) {
	if (vertex_count >= MAX_VERTICES) return;
	sscanf(line, "v %lf %lf %lf", &vertices[vertex_count].x,
		&vertices[vertex_count].y,
		&vertices[vertex_count].z);
	vertex_count++;
}

// 解析法向量数据并存储到 object
void parse_normal(char* line) {
	if (normal_count >= MAX_NORMALS) return;
	sscanf(line, "vn %lf %lf %lf", &normals[normal_count].x,
		&normals[normal_count].y,
		&normals[normal_count].z);
	normal_count++;
}

// 解析纹理坐标数据并存储到 object
void parse_texture(char* line) {
	if (texcoord_count >= MAX_TEXCOORDS) return;
	sscanf(line, "vt %lf %lf", &texcoords[texcoord_count].u,
		&texcoords[texcoord_count].v);
	texcoord_count++;
}

// 解析面数据并存储到 object
void parse_face(char* line, int k) {
	if (face_count >= MAX_FACES) return;

	// 面的格式是 "v/t/n" 或者 "v//n"
	// 使用 sscanf 或者更复杂的字符串处理来解析索引
	int v[3], vt[3], vn[3];
	if (sscanf(line, "f %d/%d/%d %d/%d/%d %d/%d/%d", &v[0], &vt[0], &vn[0],
		&v[1], &vt[1], &vn[1],
		&v[2], &vt[2], &vn[2]) == 9) {
		for (int i = 0; i < 3; i++) {
			object[k].faces[face_count].v[i] = v[i] - 1;  // obj 索引从 1 开始，需要减去 1
			object[k].faces[face_count].vt[i] = vt[i] - 1; // 纹理坐标索引
			object[k].faces[face_count].vn[i] = vn[i] - 1; // 法向量索引
		}
		face_count++;
	}
	else if (sscanf(line, "f %d//%d %d//%d %d//%d", &v[0], &vn[0],
		&v[1], &vn[1],
		&v[2], &vn[2]) == 6) {
		for (int i = 0; i < 3; i++) {
			object[k].faces[face_count].v[i] = v[i] - 1;
			object[k].faces[face_count].vn[i] = vn[i] - 1;
		}
		face_count++;
	}
}

// 加载 .obj 文件
void load_obj(const char* filename,int indexk) {
	FILE* file = fopen(filename, "r");
	if (file == NULL) {
		perror("Error opening file");
		return;
	}

	char line[256];
	while (fgets(line, sizeof(line), file)) {
		line[strcspn(line, "\n")] = '\0';  // 去掉换行符

		if (strncmp(line, "v ", 2) == 0) {
			parse_vertex(line);
		}
		else if (strncmp(line, "vn ", 3) == 0) {
			parse_normal(line);
		}
		else if (strncmp(line, "vt ", 3) == 0) {
			parse_texture(line);
		}
		else if (strncmp(line, "f ", 2) == 0) {
			parse_face(line,indexk);
		}
	}

	fclose(file);

		for (int j = 0; j < face_count; j++)
		{
			object[indexk].faces[j].points[0].x = vertices[object[indexk].faces[j].v[0] ].x;
			object[indexk].faces[j].points[0].y = vertices[object[indexk].faces[j].v[0] ].y;
			object[indexk].faces[j].points[0].z = vertices[object[indexk].faces[j].v[0] ].z;
			object[indexk].faces[j].points[1].x = vertices[object[indexk].faces[j].v[1] ].x;
			object[indexk].faces[j].points[1].y = vertices[object[indexk].faces[j].v[1] ].y;
			object[indexk].faces[j].points[1].z = vertices[object[indexk].faces[j].v[1] ].z;
			object[indexk].faces[j].points[2].x = vertices[object[indexk].faces[j].v[2] ].x;
			object[indexk].faces[j].points[2].y = vertices[object[indexk].faces[j].v[2] ].y;
			object[indexk].faces[j].points[2].z = vertices[object[indexk].faces[j].v[2] ].z;
		}
	
}

// 打印解析数据

void print_data() {
	printf("Vertices:\n");
	for (int i = 0; i < vertex_count; i++) {
		printf("v %.16lf %.16lf %.16lf\n", vertices[i].x, vertices[i].y,vertices[i].z);
	}

	printf("\nNormals:\n");
	for (int i = 0; i < normal_count; i++) {
		printf("vn %lf %lf %lf\n", normals[i].x, normals[i].y, normals[i].z);
	}

	printf("\nTexture Coordinates:\n");
	for (int i = 0; i < texcoord_count; i++) {
		printf("vt %lf %lf\n", texcoords[i].u, texcoords[i].v);
	}

	printf("\nFaces:\n");
	for (int i = 0; i < face_count; i++) {
		printf("f %d/%d/%d %d/%d/%d %d/%d/%d\n",
			object[0].faces[i].v[0] + 1, object[0].faces[i].vt[0] + 1, object[0].faces[i].vn[0] + 1,
			object[0].faces[i].v[1] + 1, object[0].faces[i].vt[1] + 1, object[0].faces[i].vn[1] + 1,
			object[0].faces[i].v[2] + 1, object[0].faces[i].vt[2] + 1, object[0].faces[i].vn[2] + 1);
	}
}


//////////////////////////////////////////////齐次平移变换-所需函数//////////////////////////////////////////////
//矩阵向量相乘
struct my_homogeneous_point matrix_multiply_vector(float matrix[][4], struct my_homogeneous_point input_v)
{
	struct my_homogeneous_point translated_v;
	translated_v.x = matrix[0][0] * input_v.x + matrix[0][1] * input_v.y + matrix[0][2] * input_v.z + matrix[0][3] * input_v.ratio;
	translated_v.y = matrix[1][0] * input_v.x + matrix[1][1] * input_v.y + matrix[1][2] * input_v.z + matrix[1][3] * input_v.ratio;
	translated_v.z = matrix[2][0] * input_v.x + matrix[2][1] * input_v.y + matrix[2][2] * input_v.z + matrix[2][3] * input_v.ratio;
	translated_v.ratio = matrix[3][0] * input_v.x + matrix[3][1] * input_v.y + matrix[3][2] * input_v.z + matrix[3][3] * input_v.ratio;
	return translated_v;
}

//齐次平移变换
void my_traslate_homogeneous(struct my_homogeneous_point* polygon, int point_count, float tx, float ty, float tz)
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
		struct my_homogeneous_point input_v;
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
void xz_my_traslate_homogeneous(struct my_homogeneous_point* polygon, int vertex_count, float theta, char k)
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
		struct my_homogeneous_point input_v;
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
void perspective_projection_homogeneous(struct Body* body, int body_count, int face_count, int point_count, int near_plane,struct Body *Project_Box)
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
				struct my_homogeneous_point input_v;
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

//////////////////////////////////////////////////判断点与多边形的位置////////////////////////////////////////////////////////
relative_position determine_position_for_a_point_in_any_polygon(struct my_homogeneous_point* polygon, int point_count, struct my_homogeneous_point input_point)
{
	//step 1：逆时针顺序生成点和多边形构成的向量
	My_3Dvector* generated_vectors = new My_3Dvector[point_count];//用于存储所有生成的向量input_point指向每个顶点	
	for (int vIndex = 0; vIndex < point_count; vIndex++)
	{
		My_3Dvector temp_vector(input_point, polygon[vIndex]);
		generated_vectors[vIndex] = temp_vector;//测试点指向窗口的顶点
	}

	//step 2：计算多边形每条边对应的角度，即每两条相邻向量之间形成的夹角，的总和（带有方向）
	//		//此处假定投影面朝向为（0,0,1）——根据实际情况设置
	My_3Dvector face_normal(0, 0, 1);
	float sigma_total_angle = 0;
	for (int eindex = 0; eindex < point_count; eindex++)
	{
		//计算窗口多边形每条边对应的角度，即每两条相邻向量之间形成的夹角，无正负
		int start_vec_index = eindex % point_count;
		int end_vec_index = (eindex + 1) % point_count;
		//相当于前面构造函数生成前一个点的dx dy dz，点乘后面一个点的x，y，z
		float dot_val = generated_vectors[start_vec_index].dot_multiply(generated_vectors[end_vec_index]);//相当于前面构造函数生成前一个点的dx dy dz，点乘后面一个点的x，y，z
		//向量除以模长得到cos夹角
		float costheta = dot_val / (generated_vectors[start_vec_index].len * generated_vectors[end_vec_index].len);
		float theta = acosf(costheta) / 3.1415926535 * 180;//这样子theta最终是角度制

		//计算相邻两条向量形成角度属于逆时针（+）还是顺时针（-）-》与投影面朝向做点乘，若大于0，则同为逆时针取﹢，否则取﹣
		My_3Dvector cross_vector = generated_vectors[start_vec_index].cross_multiply(generated_vectors[end_vec_index]);
		float sign = cross_vector.dot_multiply(face_normal) > 0 ? 1 : -1;

		sigma_total_angle += sign * theta;
	}

	delete[] generated_vectors;
	//step 3：根据累积角sigma_total_angle，确定给定点在多边形的内还是外
	//考虑到浮点数舍入误差, fabs(x)<=1e-4,认为x=0；1e-4即小数点后6位
	return fabsf(sigma_total_angle) > 1e-3 ? relative_position::inside_on : relative_position::outside;
}
//weiller
////**************************判断点和边的内外关系,里面和边上是true，外面是false
//bool determine_point_edge_position(struct my_homogeneous_point start, struct my_homogeneous_point end, struct my_homogeneous_point input_point)
//{
//	my_3Dvector edge(start, end);
//	my_3Dvector pointvec(start, input_point);
//	my_3Dvector face_normal(0, 0, 1);
//	my_3Dvector cross_vector = edge.cross_multiply(pointvec);//叉乘
//	bool sign = cross_vector.dot_multiply(face_normal) >= -EPSILON ? true : false;//>=0在li面和边上，是true
//	return sign;
//}
//
////***********************找到交点在交点数组的下标，返回索引
//int findindex(struct my_homogeneous_point point)
//{
//	for (int i = 0; i < intersection_count; i++)
//	{
//		if (point.flag == cur_intersections[i].intersection_point.flag)
//		{
//			return i; // 找到匹配，直接返回索引
//		}
//	}
//	return -1; // 如果没有找到，返回 -1 表示未找到
//}
//int findindexsub(struct my_homogeneous_point point)
//{
//	for (int i = 0; i < subject_polygon_point_count + intersection_count; i++)
//	{
//		if (newsubject_polygon[i].flag == point.flag)
//		{
//			return i; // 找到匹配，直接返回索引
//		}
//	}
//	return -1; // 如果没有找到，返回 -1 表示未找到
//}
//int findindexclip(struct my_homogeneous_point point)
//{
//	for (int i = 0; i < clipping_polygon_point_count + intersection_count; i++)
//	{
//		if (newclipping_polygon[i].flag == point.flag)
//		{
//			return i; // 找到匹配，直接返回索引
//		}
//	}
//	return -1; // 如果没有找到，返回 -1 表示未找到
//}
//
////***********************找两条线段的交点，判断在不在范围内改进版本
//int is_point_on_segment(float x, float y, my_homogeneous_point start, my_homogeneous_point end) {
//	return (x >= fmin(start.x, end.x) && x <= fmax(start.x, end.x)) &&
//		(y >= fmin(start.y, end.y) && y <= fmax(start.y, end.y));
//}
//
//
//my_homogeneous_point lineandline(my_homogeneous_point start1, my_homogeneous_point end1, my_homogeneous_point start2, my_homogeneous_point end2)
//{
//	my_homogeneous_point temp;
//	temp.z = 0;
//	temp.ratio = 1;
//
//	float A1 = end1.y - start1.y; // line1 的 A
//	float B1 = start1.x - end1.x; // line1 的 B
//	float C1 = A1 * start1.x + B1 * start1.y; // line1 的 C
//
//	float A2 = end2.y - start2.y; // line2 的 A
//	float B2 = start2.x - end2.x; // line2 的 B
//	float C2 = A2 * start2.x + B2 * start2.y; // line2 的 C
//
//	float det = A1 * B2 - A2 * B1; // 行列式
//
//	if (fabs(det) < EPSILON) { // 平行或重合
//		if (fabs(C1 - C2) < EPSILON) {
//			temp.z = -1; // 重合
//			return temp;
//		}
//		temp.z = -1; // 无交点
//		return temp;
//	}
//
//	// 计算交点
//	float xi = (B2 * C1 - B1 * C2) / det;
//	float yi = (A1 * C2 - A2 * C1) / det;
//
//	// 检查交点是否在两个线段的范围内
//	if (is_point_on_segment(xi, yi, start1, end1) && is_point_on_segment(xi, yi, start2, end2)) {
//		temp.x = xi;
//		temp.y = yi;
//		return temp; // 返回交点
//	}
//
//	temp.z = -1; // 无交点
//	return temp;
//}
//
////**************************判断点在不在线段上 改进版本
//bool onjudge(struct my_homogeneous_point start, struct my_homogeneous_point end, struct my_homogeneous_point input_point)
//{
//	float edgeX = end.x - start.x;
//	float edgeY = end.y - start.y;
//	float pointVecX = input_point.x - start.x;
//	float pointVecY = input_point.y - start.y;
//
//	if (fabs(edgeX * pointVecY - edgeY * pointVecX) > EPSILON)
//	{
//		return false;
//	}
//	// 检查点是否在线段的范围内
//	return is_point_on_segment(input_point.x, input_point.y, start, end);
//
//}
//
////***********************判断点是不是交点,是的话返回true
//bool isjudge(struct my_homogeneous_point point)
//{
//	bool sign = false;
//	for (int i = 0; i < intersection_count; i++)
//	{
//		if (fabs(point.x - cur_intersections[i].intersection_point.x) < EPSILON &&
//			fabs(point.y - cur_intersections[i].intersection_point.y) < EPSILON &&
//			fabs(point.z - cur_intersections[i].intersection_point.z) < EPSILON)
//		{
//			sign = true;
//		}
//	}
//	return sign;
//}
//bool subjudge(struct my_homogeneous_point point)
//{
//	bool sign = false;
//	for (int i = 0; i < subject_polygon_point_count; i++)
//	{
//		if (fabs(point.x - subject_polygon[i].x) < EPSILON &&
//			fabs(point.y - subject_polygon[i].y) < EPSILON &&
//			fabs(point.z - subject_polygon[i].z) < EPSILON)
//		{
//			sign = true;
//		}
//	}
//	return sign;
//}
//bool clipjudge(struct my_homogeneous_point point)
//{
//	bool sign = false;
//	for (int i = 0; i < clipping_polygon_point_count; i++)
//	{
//		if (fabs(point.x - clipping_polygon[i].x) < EPSILON &&
//			fabs(point.y - clipping_polygon[i].y) < EPSILON &&
//			fabs(point.z - clipping_polygon[i].z) < EPSILON)
//		{
//			sign = true;
//		}
//	}
//	return sign;
//}
//
//void initpos()
//{
//	relative_position pos;
//	for (int i = 0; i < subject_polygon_point_count; i++)
//	{
//		pos = determine_position_for_a_point_in_any_polygon(clipping_polygon, clipping_polygon_point_count, subject_polygon[i]);
//		subject_polygon[i].pos = pos;
//		//printf("\n%d", pos);
//		//printf("\n找到的ppos点%f %f %f", subject_polygon[i].x, subject_polygon[i].y, subject_polygon[i].z);
//	}
//}
//
//float len(struct my_homogeneous_point p1, struct my_homogeneous_point p2, struct my_homogeneous_point pi)
//{
//	float dx1 = p2.x - p1.x;
//	float dx2 = pi.x - p1.x;
//	float k;
//	if (fabs(dx2) < EPSILON)
//	{
//		k = 0.0;
//		return k;
//	}
//	k = dx2 / dx1;
//	return k;
//}
//
////*****************两个多边形求交点
//void intersection_between_polygons(struct my_homogeneous_point* clip_polygon, struct my_homogeneous_point* subject_polygon)
//{
//	initpos();
//	for (int i = 0; i < clipping_polygon_point_count; i++)
//	{
//		struct my_homogeneous_point temppoint;
//		for (int j = 0; j < subject_polygon_point_count; j++)
//		{
//			temppoint = lineandline(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[j], subject_polygon[(j + 1) % subject_polygon_point_count]);
//			if (temppoint.z == 0)//相交
//			{
//				// 一外一内
//				if (determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[j]))
//					// 相对于边来说里面->外面
//				{
//					//printf("!! %d  \n",i);
//					if (!determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[(j + 1) % subject_polygon_point_count]))
//					{
//						//printf("内—外i %d  j %d,\n", i, j);
//						cur_intersections[intersection_count].intersection_point = temppoint;
//						cur_intersections[intersection_count].visited = false;
//						cur_intersections[intersection_count].is_entry = false;//bushi ru didan
//						cur_intersections[intersection_count].intersection_point.flag = intersection_count;
//						cur_intersections[intersection_count].intersection_point.clipi = i;
//						cur_intersections[intersection_count].intersection_point.subi = j;
//						//printf("intercount %d\n", cur_intersections[intersection_count].flag);
//						intersection_count++;
//						//printf("\n找到的点%f %f %f", temppoint.x, temppoint.y, temppoint.z);
//					}
//					if (determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[(j + 1) % subject_polygon_point_count]))
//					{
//						//printf("外-内i %d  j %d,\n", i, j);
//						cur_intersections[intersection_count].intersection_point = temppoint;
//						cur_intersections[intersection_count].visited = false;
//						cur_intersections[intersection_count].is_entry = true;//shi ru dian
//						cur_intersections[intersection_count].intersection_point.flag = intersection_count;
//						cur_intersections[intersection_count].intersection_point.clipi = i;
//						cur_intersections[intersection_count].intersection_point.subi = j;
//						//printf("intercount %d\n", cur_intersections[intersection_count].intersection_point.flag);
//						intersection_count++;
//						//printf("\n找到的点%f %f %f", temppoint.x, temppoint.y, temppoint.z);
//					}
//				}
//				else if (!determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[j]))//外面->里面
//				{
//					//printf("!! %d  \n", i);
//					if (determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[(j + 1) % subject_polygon_point_count]))
//					{
//						//printf("外-内i %d  j %d,\n", i, j);
//						cur_intersections[intersection_count].intersection_point = temppoint;
//						cur_intersections[intersection_count].visited = false;
//						cur_intersections[intersection_count].is_entry = true;//shi ru dian
//						cur_intersections[intersection_count].intersection_point.flag = intersection_count;
//						cur_intersections[intersection_count].intersection_point.clipi = i;
//						cur_intersections[intersection_count].intersection_point.subi = j;
//						//printf("intercount %d\n", cur_intersections[intersection_count].intersection_point.flag);
//						intersection_count++;
//						//printf("\n找到的点%f %f %f", temppoint.x, temppoint.y, temppoint.z);
//					}
//					if (!determine_point_edge_position(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], subject_polygon[(j + 1) % subject_polygon_point_count]))
//					{
//						printf("内—外i %d  j %d,\n", i, j);
//						cur_intersections[intersection_count].intersection_point = temppoint;
//						cur_intersections[intersection_count].visited = false;
//						cur_intersections[intersection_count].is_entry = false;//bushi ru didan
//						cur_intersections[intersection_count].intersection_point.flag = intersection_count;
//						cur_intersections[intersection_count].intersection_point.clipi = i;
//						cur_intersections[intersection_count].intersection_point.subi = j;
//						//printf("intercount %d\n", cur_intersections[intersection_count].flag);
//						intersection_count++;
//						//printf("\n找到的点%f %f %f", temppoint.x, temppoint.y, temppoint.z);
//					}
//				}
//			}
//		}
//	}
//	// 插入clip
//	int kcount = 0;
//	for (int i = 0; i < clipping_polygon_point_count; i++)
//	{
//		struct my_homogeneous_point* temp = new my_homogeneous_point[30];
//		newclipping_polygon[i + kcount] = clip_polygon[i];
//
//		// 同一线段的点放入新数组
//		int num = 0;
//		for (int j = 0; j < intersection_count; j++)
//		{
//			//printf(" i_index  %d   cue_index %d onjude %d \n",i,j, onjudge(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], cur_intersections[j].intersection_point));
//			//if (onjudge(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], cur_intersections[j].intersection_point))
//			//{
//			//	temp[num++] = cur_intersections[j].intersection_point;
//			//	//printf("\n xyz %f%f%f  count %d", temp[num-1].x, temp[num-1].y, temp[num-1].z, kcount);
//			//}
//			if (cur_intersections[j].intersection_point.clipi == i)
//			{
//				temp[num++] = cur_intersections[j].intersection_point;
//			}
//		}
//
//		// 按照点的距离升序排序
//		for (int p = 0; p < num; p++)
//		{
//			for (int q = 0; q < num - 1 - p; q++)
//			{
//				float len1 = len(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], temp[q]);
//				float len2 = len(clip_polygon[i], clip_polygon[(i + 1) % clipping_polygon_point_count], temp[q + 1]);
//				if (len1 > len2) // 升序
//				{
//					// 交换 temp 数组的元素
//					struct my_homogeneous_point t;
//					t = temp[q];
//					temp[q] = temp[q + 1];
//					temp[q + 1] = t;
//				}
//			}
//		}
//
//		// 插入新的数组clip和在clip下的下标
//		for (int o = 0; o < num; o++)
//		{
//			newclipping_polygon[i + kcount + 1] = temp[o];
//			cur_intersections[findindex(temp[o])].clip_index = i + kcount + 1;
//			kcount++;
//			//printf("\n xyz %f%f%f  count %d", temp[o].x, temp[o].y, temp[o].z, kcount);
//		}
//		delete[]temp;
//	}
//	newclipping_polygon[clipping_polygon_point_count + intersection_count] = clip_polygon[0];
//
//
//	//插sub
//	int ncount = 0;
//	for (int i = 0; i < subject_polygon_point_count; i++)
//	{
//		struct my_homogeneous_point* tempp = new my_homogeneous_point[30];
//		newsubject_polygon[i + ncount] = subject_polygon[i];
//		/*printf("//  %d  \n",i);*/
//	   //同一线段的点放入新数组
//		int numm = 0;
//		for (int j = 0; j < intersection_count; j++)
//		{
//
//			//if (onjudge(subject_polygon[i], subject_polygon[(i + 1) % subject_polygon_point_count], cur_intersections[j].intersection_point))
//			//{
//			//	tempp[numm++] = cur_intersections[j].intersection_point;
//			//}
//			if (cur_intersections[j].intersection_point.subi == i)
//			{
//				tempp[numm++] = cur_intersections[j].intersection_point;
//			}
//		}
//		//按照点的距离升序排序
//		for (int p = 0; p < numm; p++)
//		{
//			for (int q = 0; q < numm - 1 - p; q++)
//			{
//
//				my_3Dvector edge1(tempp[q], subject_polygon[i]);
//				my_3Dvector edge2(tempp[q + 1], subject_polygon[i]);
//				float len1 = len(subject_polygon[i], subject_polygon[(i + 1) % subject_polygon_point_count], tempp[q]);
//				float len2 = len(subject_polygon[i], subject_polygon[(i + 1) % subject_polygon_point_count], tempp[q + 1]);
//				if (len1 > len2)//升序
//				{
//					struct my_homogeneous_point t;
//					t = tempp[q];
//					tempp[q] = tempp[q + 1];
//					tempp[q + 1] = t;
//				}
//			}
//		}
//		//插入新的数组clip和在sub下的下标
//		for (int o = 0; o < numm; o++)
//		{
//			/*printf(" index %d \n", findindex(tempp[0]));*/
//			newsubject_polygon[i + ncount + 1] = tempp[o];
//			cur_intersections[findindex(tempp[o])].subject_index = i + ncount + 1;
//			ncount++;
//		}
//		delete[]tempp;
//	}
//	newsubject_polygon[subject_polygon_point_count + intersection_count] = subject_polygon[0];
//}
/////////////////////////////////////////////////////////////////////////////////////////////
//
////定义裁剪函数,跟踪subject_polygon边界
//void trace_clip(List* list, int q, int check);
//void trace_subject(List* list, int p, int check)
//{
//	bool flag1 = false;
//	for (int j = cur_intersections[findindex(newsubject_polygon[p])].subject_index; ; j++)//传进来的p是点在当前数组下的索引，j要变成交点数组的索引
//	{
//		if (j == subject_polygon_point_count + intersection_count)
//		{
//			j = 0;
//			flag1 = true;
//			//printf("\n 1 \n");
//		}
//		if (findindex(newsubject_polygon[j]) == check && flag1 == true)//闭环
//		{
//			appendNode(list, newsubject_polygon[j]);
//			//printf("\n 2 \n");
//			break;
//		}
//		if (!isjudge(newsubject_polygon[j]))//不是交点直接加入
//		{
//			appendNode(list, newsubject_polygon[j]);
//			//printf("\n 3 \n");
//		}
//		else if (cur_intersections[findindex(newsubject_polygon[j])].is_entry)//入点
//		{
//			appendNode(list, newsubject_polygon[j]);
//			//printf("\n 4 \n");
//			cur_intersections[findindex(newclipping_polygon[j])].visited = true;
//		}
//		else
//		{
//			cur_intersections[findindex(newclipping_polygon[j])].visited = true;//出点
//			//printf("\n 5 \n");
//			//printf("suoyin %d",findindexclip(newsubject_polygon[j]));
//			trace_clip(list, findindexclip(newsubject_polygon[j]), check);
//			break;
//		}
//		flag1 = true;
//	}
//}
//
////跟踪clip_polygon边界
//void trace_clip(List* list, int q, int check)
//{
//	bool flag2 = false;
//	for (int k = cur_intersections[findindex(newclipping_polygon[q])].clip_index; ; k++)
//	{
//
//		if (k == clipping_polygon_point_count + intersection_count)
//		{
//			k = 0;
//			//printf("\n 6 \n");
//			flag2 = true;
//		}
//		if (findindex(newclipping_polygon[k]) == check && flag2 == true)//找到闭环
//		{
//			appendNode(list, newclipping_polygon[k]);
//			//printf("\n 7 \n");
//			break;
//		}
//		if (!isjudge(newclipping_polygon[k]))//0是原来图形边上的点就加入
//		{
//			appendNode(list, newclipping_polygon[k]);
//			//printf("\n 8 \n");
//
//		}
//		//一定是交点
//		else if (!cur_intersections[findindex(newclipping_polygon[k])].is_entry)//不是入点
//		{
//			appendNode(list, newclipping_polygon[k]);
//			//printf("\n 9 \n");
//			cur_intersections[findindex(newclipping_polygon[k])].visited = true;
//		}
//		else//入点
//		{
//			cur_intersections[findindex(newclipping_polygon[k])].visited = true;
//			//printf("\n 10 \n");
//			trace_subject(list, findindexsub(newclipping_polygon[k]), check);
//			break;
//		}
//		flag2 = true;
//	}
//}
//
//void weiler_athenton(struct my_homogeneous_point clip_polygon[30], struct my_homogeneous_point subject_polygon[30])
//{
//	for (int i = 0; i < intersection_count; i++)
//	{
//		List myList;
//		initList(&myList);
//		if (!cur_intersections[i].visited)
//		{
//			//printf(" cur 索引%d \n", i);
//			cur_intersections[i].visited = true;
//			int IP = i;
//			if (cur_intersections[i].is_entry)
//			{
//				trace_subject(&myList, findindexsub(cur_intersections[i].intersection_point), IP);
//			}
//			else
//			{
//				trace_clip(&myList, findindexclip(cur_intersections[i].intersection_point), IP);
//			}
//			printList(&myList);
//			//printf("*********\n");
//			Node* temp = myList.head;
//			glColor3f(1.0f, 0.0f, 0.0f);
//			glBegin(GL_POINTS);
//			while (temp != NULL && temp->next != NULL)
//			{
//				DDA(temp->data.x, temp->data.y, temp->next->data.x, temp->next->data.y);
//				temp = temp->next;
//			}
//			glEnd();
//			/*delete temp;*/
//			freeList(&myList);
//		}
//	}
//}
//


bool Southdetermine_point_edge_position(my_homogeneous_point edge_start_point, my_homogeneous_point edge_end_point, my_homogeneous_point given_point)
{
	My_3Dvector face_normal(0, 0, 1);
	My_3Dvector startLine(edge_start_point, edge_end_point);
	My_3Dvector endLine(edge_start_point, given_point);
	My_3Dvector cross_vector = startLine.cross_multiply(endLine);
	return cross_vector.dot_multiply(face_normal) >= 0 ? false : true;
}

struct my_homogeneous_point compute_intersection(struct my_homogeneous_point clip_start, struct my_homogeneous_point clip_end, 
	struct my_homogeneous_point cur_point,struct my_homogeneous_point next_point)
{
	struct my_homogeneous_point intersection;

	// 计算裁剪边和被裁剪边的向量
	double dx1 = clip_end.x - clip_start.x;
	double dy1 = clip_end.y - clip_start.y;

	double dx2 = next_point.x - cur_point.x;
	double dy2 = next_point.y - cur_point.y;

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
	double t = ((cur_point.x - clip_start.x) * dy2 - (cur_point.y - clip_start.y) * dx2) / denominator;

	// 计算交点位置
	intersection.x = clip_start.x + t * dx1;
	intersection.y = clip_start.y + t * dy1;
	intersection.z = 0; // 假设 z 坐标为 0，因为这是 2D 裁剪
	intersection.ratio = 1;

	return intersection;
}

void Sutherland_Hodgman_Clipping(const struct my_homogeneous_point* clipping_polygon, const struct my_homogeneous_point* subject_polygon, int subject_count)
{
	int clip_count = 4;
	clipped_face.clear();
	std::vector<my_homogeneous_point> input_polygon(subject_polygon, subject_polygon + subject_count);
	std::vector<my_homogeneous_point> output_polygon;

	for (int i = 0; i < clip_count; i++)
	{
		struct my_homogeneous_point clip_start = clipping_polygon[i];
		struct my_homogeneous_point clip_end = clipping_polygon[(i + 1) % clip_count];

		output_polygon.clear();

		for (size_t j = 0; j < input_polygon.size(); j++)
		{
			struct my_homogeneous_point cur_point = input_polygon[j];
			struct my_homogeneous_point next_point = input_polygon[(j + 1) % input_polygon.size()];

			bool cur_position = !Southdetermine_point_edge_position(clip_start, clip_end, cur_point);
			bool next_position = !Southdetermine_point_edge_position(clip_start, clip_end, next_point);

			if (cur_position && next_position)
			{
				output_polygon.push_back(next_point);
			}
			else if (cur_position && !next_position)
			{
				struct my_homogeneous_point intersection = compute_intersection(clip_start, clip_end, cur_point, next_point);
				if (intersection.z != -1) {
					
					output_polygon.push_back(intersection);
				}
			}
			else if (!cur_position && next_position)
			{
				struct my_homogeneous_point intersection = compute_intersection(clip_start, clip_end, cur_point, next_point);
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
my_homogeneous_point* transform(std::vector<my_homogeneous_point> result_face)
{
	my_homogeneous_point* result = new my_homogeneous_point[result_face.size()];
	if (!result_face.empty())
	{
		memcpy(result, &result_face[0], result_face.size() * sizeof(my_homogeneous_point));
	}
	return result;
}
void Draw_face(vector<my_homogeneous_point> face_point, int point_count)
{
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
	double x;
	double dx;
	int ymin;
	int xmax;
	int xmin;
	double zmax;
	double zmin;
	Edge* next;

};
void createET(const vector<tuple<double,double,double>>& polygon, int y_start, vector<Edge*>& et)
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
		double zmin = get<2>(polygon[low_index]);
		double zmax = get<2>(polygon[up_index]);

		// 平边处理
		if (ymax == low_y) {
			continue;
		}

		// 计算水平的 x 增量
		double dy = get<1>(polygon[up_index]) - get<1>(polygon[low_index]);
		double dx;
		if (dy != 0) {
			dx = (get<0>(polygon[up_index]) - get<0>(polygon[low_index])) / dy;
		}
		else {
			dx = 0; // 对于水平线，dx是无穷大的，或者直接设置为0。
		}
		double x = get<0>(polygon[low_index]);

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
		ymin = low_y;

		Edge* e = new Edge{ ymax,x,dx,ymin,xmax,xmin,zmax,zmin };
		if (et[low_y - y_start] != nullptr)
		{
			//e插入,按x从小到大
			Edge* temp = et[low_y - y_start];
			if (e->x < temp->x || e->x == temp->x && e->dx < temp->dx)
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
					if (next == nullptr || (next->x > e->x || next->x == e->x && next->dx > e->dx))//找到位置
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
void findMinMaxY(const vector<tuple<double, double, double>>& polygon, int& ymin, int& ymax)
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
//扫描线填充多边形
void fillPolygon(const vector<tuple<double, double, double>>& polygon, struct Color color)
{
	int ymin, ymax;
	findMinMaxY(polygon, ymin, ymax);
	vector<Edge*> et(ymax - ymin + 1);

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
					if (aet[i]->x > 0) {
						x_start = (int)(aet[i]->x + 0.5f); // 取整
					}
					else {
						x_start = (int)(-aet[i]->x - 0.5f);
					}if (aet[i + 1]->x > 0) {
						x_end = (int)(aet[i + 1]->x + 0.5f);
					}
					else {
						x_end = (int)(-aet[i + 1]->x - 0.5f);
					}
					double z1 = (aet[i]->zmax - aet[i]->zmin) * (y - aet[i]->ymin) / (aet[i]->ymax - aet[i]->ymin) + aet[i]->zmin;
					double z2 = (aet[i + 1]->zmax - aet[i + 1]->zmin) * (y - aet[i + 1]->ymin) / (aet[i + 1]->ymax - aet[i + 1]->ymin) + aet[i + 1]->zmin;
					double z;
					for (int x = x_start; x >= x_end; x--) {
							z = 1.0 * (z2 - z1) * (x - x_start) / (x_end - x_start) + z1;
							if (z > Szbuffer[x][y])
							{
								// 更新zbuffer的深度
								Szbuffer[x][y] = z;
								Spixels[x][y * 3 + 0] = color.r;
								Spixels[x][y * 3 + 1] = color.g;
								Spixels[x][y * 3 + 2] = color.b;
							}
						
					}
					
					for (int x = x_start; x <= x_end; x++) {
							z = 1.0*(z2 - z1) * (x - x_start) / (x_end - x_start) + z1;
							if (z > Szbuffer[x][y])
							{
								// 更新zbuffer的深度
								Szbuffer[x][y] = z;
								Spixels[x][y * 3 + 0] = color.r;
								Spixels[x][y * 3 + 1] = color.g;
								Spixels[x][y * 3 + 2] = color.b;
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
	} while ( y <= ymax);

	// 释放动态内存
	clearET(et);
}

//剔除算法
bool computeNormal(const my_homogeneous_point* points)  //计算每个面的法向量//保留的面true
{
	const my_homogeneous_point& v0 = points[0];
	const my_homogeneous_point& v1 = points[1];
	const my_homogeneous_point& v2 = points[2];
	my_homogeneous_point v = { 0,0,-1 };
	my_homogeneous_point edge1;
	edge1.x = v1.x - v0.x;
	edge1.y = v1.y - v0.y;
	edge1.z = v1.z - v0.z;
	edge1.ratio = 0;  //第一个向量

	my_homogeneous_point edge2;
	edge2.x = v2.x - v0.x;
	edge2.y = v2.y - v0.y;
	edge2.z = v2.z - v0.z;
	edge2.ratio = 0;  //第二个向量

	// 叉乘计算法线
	my_homogeneous_point normal;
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
	return (k < 0);

}

//// 计算平面方程系数

void calculatePlane(face fc, double* A, double* B, double* C, double* D )
{
	// 计算两个向量

	double v1x = fc.points[1].x - fc.points[0].x;
	double v1y = fc.points[1].y - fc.points[0].y;
	double v1z = fc.points[1].z - fc.points[0].z;

	double v2x = fc.points[2].x - fc.points[0].x;
	double v2y = fc.points[2].y - fc.points[0].y;
	double v2z = fc.points[2].z - fc.points[0].z;

	// 计算向量叉积，得到平面的法向量
	*A = v1y * v2z - v1z * v2y;
	*B = v1z * v2x - v1x * v2z;
	*C = v1x * v2y - v1y * v2x;

	// 计算 D
	*D = -(*A * fc.points[0].x + *B * fc.points[0].y + *C * fc.points[0].z);


	// 规范化法向量 (可选，使方程更简洁)
	double magnitude = sqrt((*A) * (*A) + (*B) * (*B) + (*C) * (*C));
	if (magnitude > 0) {
		*A /= magnitude;
		*B /= magnitude;
		*C /= magnitude;
		*D /= magnitude;
	}
}
typedef struct {
	double x;
	double y;
} Point;

// 判断点是否在多边形内 (射线法)
int isPointInPolygonRayCasting(Point p,face* fc, int n) {
	int crossCount = 0;
	double x1, y1, x2, y2;

	for (int i = 0; i < n; i++) {
		x1 = (*fc).points[i].x;
		y1 = (*fc).points[i].y;
		x2 = (*fc).points[(i + 1) % n].x; // 循环到第一个点
		y2 = (*fc).points[(i + 1) % n].y;

		// 射线与边相交的情况
		if ((y1 <= p.y && p.y < y2) || (y2 <= p.y && p.y < y1)) {
			double x = (p.y - y1) * (x2 - x1) / (y2 - y1) + x1;
			if (x > p.x) {
				crossCount++;
			}
		}
	}
	return (crossCount % 2 == 1); // 奇数则在多边形内
}
void zbuffer(Body bd[], int bodyct,int fct)
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Spixels[i][j * 3 + 0] = 255;
			Spixels[i][j * 3 + 1] = 255;
			Spixels[i][j * 3 + 2] = 255;
			Szbuffer[i][j] = -999;
			for (int p = 0; p < bodyct; p++)
			{
				for (int k = 0; k < fct; k++)
				{
					if (!computeNormal(bd[p].faces[k].points))
					{
						continue;
					}

					Point pts = { i ,j };
					//判断点（i，j）是否在投影多边形内
					if (isPointInPolygonRayCasting(pts, &ortho_Box[p].faces[k], 4))
					{
						//ortho_Box[p]
						double A, B, C, D;
						calculatePlane(bd[p].faces[k], &A, &B, &C, &D);
						float z = -(A * i + B * j + D) / C;
						if (z > Szbuffer[i][j])
						{
							// 更新zbuffer的深度
							Szbuffer[i][j] = z;
							Spixels[i][j * 3 + 0] = bd[p].faces[k].color.r;
							Spixels[i][j * 3 + 1] = bd[p].faces[k].color.g;
							Spixels[i][j * 3 + 2] = bd[p].faces[k].color.b;
						}
						if (Szbuffer[i][j] != -999)
						{
							
								//计算颜色并显示
								glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
								glBegin(GL_POINTS);
								glVertex2i(i, j);
								glEnd();
							
						}
					}
				}
			}
		}
	}
}


void Zzbuffer(Body bd[], int bodyct,int face_count,int face_point_count)
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Spixels[i][j * 3 + 0] = 255;
			Spixels[i][j * 3 + 1] = 255;
			Spixels[i][j * 3 + 2] = 255;
			Szbuffer[i][j] = -9999;
		}
	}

	for (int p = 0; p < bodyct; p++)
	{
		for (int k = 0; k < face_count; k++)
		{
			if (!computeNormal(bd[p].faces[k].points))
			{
				continue;
			}
			vector<tuple<double, double, double>> polygon;
			Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

			//Sutherland_Hodgman_Clipping(clipping_polygon, Project_object[p].faces[k].points, face_point_count);

			for (int a = 0; a < clipped_face.size(); a++)
			{
				polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
			}
			//glColor3f(0,255,255);
			if (judgex < 0) {
				Draw_face(clipped_face, clipped_face.size());
			}
			 
			//polygon.push_back({ Project_Box[p].faces[k].points[0].x ,Project_Box[p].faces[k].points[0].y,Project_Box[p].faces[k].points[0].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[1].x ,Project_Box[p].faces[k].points[1].y,Project_Box[p].faces[k].points[1].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[2].x ,Project_Box[p].faces[k].points[2].y,Project_Box[p].faces[k].points[2].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[3].x ,Project_Box[p].faces[k].points[3].y,Project_Box[p].faces[k].points[3].z });
			fillPolygon(polygon, Box[p].faces[k].color);
		}
	}
	if (judgez < 0) {
		for (int i = 0; i < WINDOW_WIDTH; i++)
		{
			for (int j = 0; j < WINDOW_HEIGHT; j++)
			{
				if (Szbuffer[i][j] != -999)
				{
					//计算颜色并显示
					glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
					glBegin(GL_POINTS);
					glVertex2i(i, j);
					glEnd();
				}
			}
		}
	}
}

void Zzbufferlight(Body bd[], int bodyct, int face_count, int face_point_count)
{
	// 遍历屏幕上的每一行
	for (int i = 0; i < WINDOW_WIDTH; i++)
	{
		// 把帧缓冲区的相应行置成底色，把z缓冲区的各个单元置成最小值
		for (int j = 0; j < WINDOW_HEIGHT; j++)
		{
			Spixels[i][j * 3 + 0] = 255;
			Spixels[i][j * 3 + 1] = 255;
			Spixels[i][j * 3 + 2] = 255;
			Szbuffer[i][j] = -9999;
		}
	}

	for (int p = 0; p < bodyct; p++)
	{
		for (int k = 0; k < face_count; k++)
		{
			if (!computeNormal(bd[p].faces[k].points))
			{
				continue;
			}
			vector<tuple<double, double, double>> polygon;
			//Sutherland_Hodgman_Clipping(clipping_polygon, Project_Box[p].faces[k].points, face_point_count);

			Sutherland_Hodgman_Clipping(clipping_polygon, Project_object[p].faces[k].points, face_point_count);

			for (int a = 0; a < clipped_face.size(); a++)
			{
				polygon.push_back({ clipped_face[a].x, clipped_face[a].y, clipped_face[a].z });
			}
			//glColor3f(0,255,255);
			if (judgex < 0) {
				Draw_face(clipped_face, clipped_face.size());
			}

			//polygon.push_back({ Project_Box[p].faces[k].points[0].x ,Project_Box[p].faces[k].points[0].y,Project_Box[p].faces[k].points[0].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[1].x ,Project_Box[p].faces[k].points[1].y,Project_Box[p].faces[k].points[1].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[2].x ,Project_Box[p].faces[k].points[2].y,Project_Box[p].faces[k].points[2].z });
			//polygon.push_back({ Project_Box[p].faces[k].points[3].x ,Project_Box[p].faces[k].points[3].y,Project_Box[p].faces[k].points[3].z });
			fillPolygon(polygon, Box[p].faces[k].color);
		}
	}
	if (judgez < 0) {
		for (int i = 0; i < WINDOW_WIDTH; i++)
		{
			for (int j = 0; j < WINDOW_HEIGHT; j++)
			{
				if (Szbuffer[i][j] != -999)
				{
					//计算颜色并显示
					glColor3f(Spixels[i][j * 3 + 0], Spixels[i][j * 3 + 1], Spixels[i][j * 3 + 2]);
					glBegin(GL_POINTS);
					glVertex2i(i, j);
					glEnd();
				}
			}
		}
	}
}

//投影方式、modelview方式设置+
void reshape(int w, int h)
{
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);//视口，相当于裁剪
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	if (w <= h)
		glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
			-nearplane_distance, farplane_distance); //相对于视点
	else
		glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height, 0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height,
			-nearplane_distance, farplane_distance);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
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
//	//gluLookAt(-200, 200, 200, 0, 0, 0, 0, 1, 0);
//}

//绘制内容
void display(void)
{
	glClearColor(1.f, 1.f, 1.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	draw_coordinate(); //绘制坐标系


	glColor3f(157.0 / 256, 195.0 / 256, 230.0 / 256);
	//initMap(&map, intersection_count);
	//绘制clipping_polygon,默认顶点之间通过直线段相连

	glBegin(GL_POINTS);
			DDA(0,0,250,0);
			DDA(0, 200, 0, 0);
			DDA(250,0, 250, 200);
			DDA(0, 200, 250, 200);
	
	glEnd();
	glColor3f(0,0,0);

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

	perspective_projection_homogeneous(Box, 2, 6, 4, nearplane_distance,Project_Box);
	if (judgex > 0) {
		glBegin(GL_POINTS);
		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				DDA(Project_Box[i].faces[j].points[0].x, Project_Box[i].faces[j].points[0].y, Project_Box[i].faces[j].points[1].x, Project_Box[i].faces[j].points[1].y);
				DDA(Project_Box[i].faces[j].points[1].x, Project_Box[i].faces[j].points[1].y, Project_Box[i].faces[j].points[2].x, Project_Box[i].faces[j].points[2].y);
				DDA(Project_Box[i].faces[j].points[2].x, Project_Box[i].faces[j].points[2].y, Project_Box[i].faces[j].points[3].x, Project_Box[i].faces[j].points[3].y);
				DDA(Project_Box[i].faces[j].points[3].x, Project_Box[i].faces[j].points[3].y, Project_Box[i].faces[j].points[0].x, Project_Box[i].faces[j].points[0].y);
			}
		}
		glEnd();
	}

	if (Allcount == 0)
	{
		Allcount++;
		load_obj("C:\\Users\\khenry\\Desktop\\test.obj",0);
		//load_obj("C:\\Users\\19757\\Desktop\\lily-impeller.obj",0); 
		//print_data();
	}

	//perspective_projection_homogeneous(object, 1, face_count, 3, nearplane_distance, Project_object);
	//glBegin(GL_POINTS);
	//if (judgex > 0)
	//{
	//	for (int i = 0; i < 1; i++)
	//	{
	//		for (int j = 0; j < face_count; j++)
	//		{
	//			DDA(Project_object[i].faces[j].points[0].x, Project_object[i].faces[j].points[0].y, Project_object[i].faces[j].points[1].x, Project_object[i].faces[j].points[1].y);
	//			DDA(Project_object[i].faces[j].points[1].x, Project_object[i].faces[j].points[1].y, Project_object[i].faces[j].points[2].x, Project_object[i].faces[j].points[2].y);
	//			DDA(Project_object[i].faces[j].points[2].x, Project_object[i].faces[j].points[2].y, Project_object[i].faces[j].points[0].x, Project_object[i].faces[j].points[0].y);
	//		}
	//	}
	//	glEnd();
	//}

	if (judgex < 0)
	{
		//zbuffer(Box, 2, 6);
		Zzbuffer(Box, 2, 6, 4);//只能用透视投影的填充
		//Zzbuffer(object, 1, face_count, 3);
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

	/*delete[] cur_intersections;*/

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


	////判断点与裁剪窗口的位置
	//relative_position pos = determine_position_for_a_point_in_any_polygon(clipping_polygon, clipping_polygon_point_count, subject_polygon);
	//switch (pos)
	//{
	//case inside_on:
	//	printf("point is inside or on a polygon edge\n");
	//	break;
	//case outside:
	//	printf("point is outside a polygon edge\n");
	//	break;
	//default:
	//	break;
	// 
	//}

	glutSwapBuffers();
	intersection_count = 0;
	//vertex_count = 0;
	//normal_count = 0;
	//texcoord_count = 0;
	//face_count = 0;
}

//键盘交互事件
void keyboard(unsigned char key, int x, int y)
{
	switch (key)
	{
	case 'w':
	case 'W':
	{
		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				my_traslate_homogeneous(Box[i].faces[j].points, 4, 0, 10, 0);
			}
		}

		for (int i = 0; i < 1; i++)
		{
			for (int j = 0; j < face_count; j++)
			{
				my_traslate_homogeneous(object[i].faces[j].points, 3, 0, 10, 0);
			}
		}
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, 3, 0);//向Y轴正方向移动1个单元		
		glutPostRedisplay();
		break;
	}
	case 's':
	case 'S':
	{
		for (int i = 0; i < 1; i++)
		{
			for (int j = 0; j < face_count; j++)
			{
				my_traslate_homogeneous(object[i].faces[j].points, 3, 0, -10, 0);
			}
		}

		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				my_traslate_homogeneous(Box[i].faces[j].points, 4, 0, -10, 0);
			}
		}
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, 0, -3, 0);//向Y轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'a':
	case 'A':
	{
		for (int i = 0; i < 1; i++)
		{
			for (int j = 0; j < face_count; j++)
			{
				my_traslate_homogeneous(object[i].faces[j].points, 3, -10, 0, 0);
			}
		}

		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				my_traslate_homogeneous(Box[i].faces[j].points, 4, -10, 0, 0);
			}
		}
		//my_traslate_homogeneous(clipping_polygon, clipping_polygon_point_count, -3, 0, 0);//向X轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'd':
	case 'D':
	{
		for (int i = 0; i < 1; i++)
		{
			for (int j = 0; j < face_count; j++)
			{
				my_traslate_homogeneous(object[i].faces[j].points, 3, 10, 0, 0);
			}
		}

		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 6; j++)
			{
				my_traslate_homogeneous(Box[i].faces[j].points, 4, 10, 0, 0);
			}
		}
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
		for (int i = 0; i < 1; i++)
		{
			for (int j = 0; j < face_count; j++)
			{
				my_traslate_homogeneous(object[i].faces[j].points, 3, 0, 0, -10);
			}
		}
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

void cs()
{
	intersection_count = 0;
	delete[] cur_intersections;
	delete[] newclipping_polygon;
	delete[] newsubject_polygon;
	cur_intersections = new struct iPoint[30];
	newclipping_polygon = new my_homogeneous_point[30];
	newsubject_polygon = new my_homogeneous_point[30];
}


void mouse(int button, int state, int x, int y)
{
	switch (button)
	{
	case GLUT_LEFT_BUTTON:
		if (state == GLUT_DOWN)
		{
			for (int i = 0; i < 2; i++)
			{
				for (int j = 0; j < 6; j++)
				{
					
					xz_my_traslate_homogeneous(Box[i].faces[j].points, 4, 3.14 / 180 * 15, 'x');
				
				}
			}
			//for (int i = 0; i < 1; i++)
			//{
			//	for (int j = 0; j < face_count; j++)
			//	{

			//		xz_my_traslate_homogeneous(object[i].faces[j].points, 3, 3.14 / 180 * 15, 'x');

			//	}
			//}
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
			for (int i = 0; i < 2; i++)
			{
				for (int j = 0; j < 6; j++)
				{

					xz_my_traslate_homogeneous(Box[i].faces[j].points, 4, 3.14 / 180 * 15, 'y');

				}
			}
	/*		for (int i = 0; i < 1; i++)
			{
				for (int j = 0; j < face_count; j++)
				{

					xz_my_traslate_homogeneous(object[i].faces[j].points, 3, 3.14 / 180 * 15, 'y');

				}
			}*/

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
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
	glutInitWindowSize(nearplane_width, nearplane_height);
	glutInitWindowPosition(100, 100);
	glutCreateWindow("平移变换");


	init();

	glutReshapeFunc(reshape);
	glutDisplayFunc(display);


	//cs();

	glutKeyboardFunc(keyboard);
	glutMouseFunc(mouse);
	glutMainLoop();
	return 0;
}


