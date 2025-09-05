#pragma once
#include<malloc.h>
#include<math.h>


//空间位置
//enum relative_position
//{
//	inside_on,
//	outside
//};

//齐次坐标下的点
//struct my_homogeneous_point
//{
//	float x;
//	float y;
//	float z;
//	float ratio=1;
//	//int flag = -1;
//	//int subi = -1;
//	//int clipi = -1;
//
//	//enum relative_position pos = relative_position::inside_on;
//};


//struct iPoint {
//	Vertex intersection_point; // 交点坐标
//	int clip_index = 0; // 在裁剪多边形中的下标
//	int subject_index = 0; // 在被裁剪多边形中的下标
//	bool visited = false; // 是否已经访问过
//	bool is_entry = false; // 是否为入点
//};


//typedef struct Color
//{
//	float r ;
//	float g ;
//	float b ;
//}Color;
typedef struct Color
{
	float r;
	float g;
	float b;
	Color operator +(Color a)
	{
		return Color{ r + a.r,g + a.g,b + a.b };
	}
	Color operator -(Color a)
	{
		return Color{ r - a.r,g - a.g,b - a.b };
	}
	Color operator *(float a)
	{
		return Color{ r * a,g * a,b * a };
	}
	Color operator /(float a)
	{
		return Color{ r / a,g / a,b / a };
	}
}Color;
typedef struct Vertex {
	float x, y, z;
	float ratio = 1;
}Vertex;
typedef struct normal {
	float x, y, z;
	float ratio = 1;
} Normal;

typedef struct Texture {
	float u, v;
	Texture operator -(Texture a)
	{
		return Texture{ u - a.u,v - a.v };
	}
	Texture operator +(Texture a)
	{
		return Texture{ u + a.u,v + a.v };
	}
	Texture operator /(float a)
	{
		return Texture{ u / a,v / a };
	}

} Texture;

#define MAX_VERTICES 100000
#define MAX_NORMALS 100000
#define MAX_TEXCOORDS 100000
#define MAX_FACES 100000
// 定义结构来存储面的信息（每个面包含顶点、纹理坐标、法向量的索引）
typedef struct {
	Vertex points[4];
	Color color;
	int v[3]; // 顶点索引
	int vt[3]; // 纹理坐标索引
	int vn[3]; // 法向量索引
} face;
typedef struct Body
{
	face faces[MAX_FACES];
	Vertex vertices[MAX_VERTICES];
	Normal normals[MAX_NORMALS];
	Texture texcoords[MAX_TEXCOORDS];
	int vertex_count, normal_count, texcoord_count, face_count;
	Color materialcolor;
	float ka;
	float kd;
	float ks;
	float shininess;
	float reflection;
	float refraction;
	Vertex AABB[2];
} Body;
//typedef struct Body
//{
//	face faces[MAX_FACES];
//	Vertex vertices[MAX_VERTICES];
//	Normal normals[MAX_NORMALS];
//	Texture texcoords[MAX_TEXCOORDS];
//	int vertex_count , normal_count , texcoord_count , face_count;
//} Body;


//定义向量
class my_3Dvector
{
public:
	float dx;
	float dy;
	float dz;

public:
	my_3Dvector() {}
	my_3Dvector(float x, float y, float z)
	{
		dx = x;
		dy = y;
		dz = z;
	}
	//start点指向end点的向量
	my_3Dvector(Vertex start, Vertex end)
	{
		dx = end.x - start.x;
		dy = end.y - start.y;
		dz = end.z - start.z;
	}
	//叉乘 this X input_vector
	my_3Dvector cross(const my_3Dvector& input_vector)
	{
		float new_dx = dy * input_vector.dz - dz * input_vector.dy;
		float new_dy = dz * input_vector.dx - dx * input_vector.dz;
		float new_dz = dx * input_vector.dy - dy * input_vector.dx;
		return my_3Dvector(new_dx, new_dy, new_dz);
	}
	//点乘 this * input_vector
	float dot(const my_3Dvector& input_vector) const
	{
		return dx * input_vector.dx + dy * input_vector.dy + dz * input_vector.dz;
	}
	//相加 this + input_vector
	my_3Dvector operator +(const my_3Dvector& input_vector)
	{
		return my_3Dvector(dx + input_vector.dx, dy + input_vector.dy, dz + input_vector.dz);
	}
	//相减 this - input_vector
	my_3Dvector operator -(const my_3Dvector& input_vector)
	{
		return my_3Dvector(dx - input_vector.dx, dy - input_vector.dy, dz - input_vector.dz);
	}
	//乘以常数
	my_3Dvector operator * (const float& cons)
	{
		return my_3Dvector(dx * cons, dy * cons, dz * cons);
	}
	//获得向量本身的长度
	float length() const
	{
		return sqrtf(dx * dx + dy * dy + dz * dz);
	}
	//对向量归一化
	void normalized()
	{
		float dir_len = length();
		if (dir_len > 1e-4)
		{
			dx /= dir_len;
			dy /= dir_len;
			dz /= dir_len;
		}
	}
};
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
	My_3Dvector(Vertex start, Vertex end)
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

//定义裁剪结果多边形顶点表list
typedef struct Node {
	struct Vertex data;
	struct Node* next;
} Node;

typedef struct List {
	Node* head;
} List;

void initList(List* list) {
	list->head = NULL;
}

Node* createNode(struct Vertex _data) {
	Node* newNode = (Node*)malloc(sizeof(Node));
	newNode->data = _data;
	newNode->next = NULL;
	return newNode;
}

void appendNode(List* list, struct Vertex data) {//在尾部添加新节点
	Node* newNode = createNode(data);
	if (list->head == NULL) {
		list->head = newNode;
	}
	else {
		Node* temp = list->head;
		while (temp->next != NULL) {
			temp = temp->next;
		}
		temp->next = newNode;
	}
}

void printList(List* list) {
	Node* temp = list->head;
	while (temp != NULL) {
		//printf("Point: (%.2f, %.2f, %.2f)\n", temp->data.x, temp->data.y, temp->data.z);
		temp = temp->next;
	}
}

void freeList(List* list) {
	Node* temp = list->head;
	while (temp != NULL) {
		Node* toDelete = temp;
		temp = temp->next;
		free(toDelete);
	}
	list->head = NULL;
}


//定义map结构体
typedef struct {
	List** lists; // 数组指针，每个元素指向一个链表
	int size;      // Map的大小
} Map;

// 初始化Map
void initMap(Map* map, int size) {
	map->lists = (List**)malloc(size * sizeof(List*));
	map->size = size;
	for (int i = 0; i < size; i++) {
		map->lists[i] = (List*)malloc(sizeof(List));
		initList(map->lists[i]);
	}
}

// 在Map中插入链表
void insertMap(Map* map, int key, List* list) {
	if (key < 0 || key >= map->size) {
		return;
	}

	Node* current = list->head;
	while (current != NULL) {
		appendNode(map->lists[key], current->data);
		current = current->next;
	}
}

// 访问Map中的链表
List* getListFromMap(Map* map, int key) {
	if (key < 0 || key >= map->size) {
		return NULL; // 键超出范围，返回NULL
	}
	return map->lists[key];
}
class lightvec_color {
public:
	// 构造函数
	lightvec_color() {}
	lightvec_color(float x, float y, float z) : x(x), y(y), z(z) {}

	// 向量加法
	lightvec_color operator+(const lightvec_color& other) const {
		return lightvec_color(x + other.x, y + other.y, z + other.z);
	}

	// 向量减法
	lightvec_color operator-(const lightvec_color& other) const {
		return lightvec_color(x - other.x, y - other.y, z - other.z);
	}

	// 向量与标量乘法
	lightvec_color operator*(float scalar) const {
		return lightvec_color(x * scalar, y * scalar, z * scalar);
	}
	// 向量与标量chufa
	lightvec_color operator/(float scalar) const {
		return lightvec_color(x / scalar, y / scalar, z / scalar);
	}
	// 向量点积
	float dot(const lightvec_color& other) const {
		return x * other.x + y * other.y + z * other.z;
	}

	// 点乘（返回类型为 lightvec, 用于类似 .dotcross 操作）
	lightvec_color vecdot(const lightvec_color& other) const {
		return lightvec_color(x * other.x, y * other.y, z * other.z);
	}
	lightvec_color normalize() const {
		float len = std::sqrt(x * x + y * y + z * z);
		return lightvec_color(x / len, y / len, z / len);


	}
	// 提供下标访问器
	float operator[](int idx) const {
		if (idx == 0) return x;
		if (idx == 1) return y;
		return z;
	}

public:
	float x, y, z;
};
class phonglighting_color {
public:

	//构造函数
	phonglighting_color(const lightvec_color& ambient, const lightvec_color& light, const lightvec_color& tex, float ka, float kd, float ks, float shininess)
		: ambientcolor(ambient), lightcolor(light), texcolor(tex), shininess(shininess), ka(ka), kd(kd), ks(ks) {}

	// 计算环境光
	lightvec_color calculateambient() const {
		//float ka = 0.3;
		// return ambientcolor * ka;
		return ambientcolor * ka;//环境光 乘 材质再乘环境光反射系数？
	}

	// 计算漫反射光
	lightvec_color calculatediffuse(const lightvec_color& lightdir, const lightvec_color& normal) const {//漫反射率？？
		//float kd = 0.6;//漫反射系数
		float dotproduct = std::max(0.0f, lightdir.dot(normal)); //入射光方向定义为物体表面指向光源，normal物体表面法向量 //即当法向量与入射光之间的夹角超过超过九十度则不予考虑
		//归一化normalize

		//printf("lightdir %lf %lf %lf \n", lightdir.x, lightdir.y, lightdir.z);
		//printf("dot diffuse%f\n", dotproduct);
		return (lightcolor * dotproduct) * kd;
		// return (lightcolor * dotproduct) * kd;
	}

	// 计算镜面反射光
	lightvec_color calculatespecular(const lightvec_color& lightdir, const lightvec_color& viewdir, const lightvec_color& normal) const {
		//float ks = 0.8;//反射系数
		//光线方向与视角方向点成，出来个浮点数，再和视角方向的xyz分别乘，镜面反射公式，
		//lightvec temp = normal * (2 * lightdir.dot(normal));  // 反射向量计算
		//lightvec reflection = (temp-lightdir).normalize() ;
		//float dotproduct = std::max(0.0f, reflection.dot(viewdir));//viewidr向量指向视点

		//半角向量，blinn phong
		lightvec_color half_light = (lightdir + viewdir).normalize();
		float dotproduct = max(0.0f, half_light.dot(normal));
		//return lightcolor * std::pow(dotproduct, shininess) * ks;
		return lightcolor* std::pow(dotproduct, shininess) * ks;  //向量和标量相乘
	}
	// 计算最终的光照结果
	lightvec_color result_light(const lightvec_color& lightdir, const lightvec_color& normal, const lightvec_color& viewdir) const {
		lightvec_color ambient = calculateambient();  // 计算环境光
		lightvec_color diffuse = calculatediffuse(lightdir, normal);  // 计算漫反射光
		lightvec_color specular = calculatespecular(lightdir, viewdir, normal);  // 计算镜面反射光

		// 合并光照结果
		//return ambient+diffuse;
		return ambient + diffuse + specular;
		//return (ambient + diffuse + specular).vecdot(texcolor);
	}
private:
	lightvec_color ambientcolor;//环境光颜色
	lightvec_color lightcolor;//点光源颜色
	lightvec_color texcolor;//材质颜色
	float shininess;//高光系数，控制高光锐利度
	float ka, kd, ks;
};