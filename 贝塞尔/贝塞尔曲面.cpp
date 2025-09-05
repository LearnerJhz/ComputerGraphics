//绘制的蓝色的就是贝塞尔曲面，老师说不用4*5的网格，形状差不多对就行了。
 //控制点的网格是黑色的
//鼠标左键和右键控制绕x和y轴旋转，中键绕z轴旋转
//投影用的是自己的投影，网格用DDA画的
#define GLUT_DISABLE_ATEXIT_HACK
#include <vector>
#include "GLUT.H" 

 
int nearplane_width = 600; //视景体宽度
int nearplane_height = 600; //视景体高度
int nearplane_distance = 500; //视景体近平面与视点距离
int farplane_distance = nearplane_distance + 300; //视景体远平面与视点距离

float eye_x = 20;
float eye_z = 20;
float theta = 0;
float radius = 20;
 
#include <math.h> 

//三维空间中的点坐标
struct my_3D_point_coord
{
	float x;
	float y;
	float z;
	float ratio;
};


//定义向量
class Bezier_3Dvector
{
public:
	float dx;
	float dy;
	float dz;
	float len;
public:
	Bezier_3Dvector() {}

	Bezier_3Dvector(float x, float y, float z)
	{
		dx = x;
		dy = y;
		dz = z;

		len = sqrtf(powf(dx, 2) + powf(dy, 2) + powf(dz, 2));
	}

	//start点指向end点的向量
	Bezier_3Dvector(my_3D_point_coord start, my_3D_point_coord end)
	{
		dx = end.x - start.x;
		dy = end.y - start.y;
		dz = end.z - start.z;

		len = sqrtf(powf(dx, 2) + powf(dy, 2) + powf(dz, 2));
	}

	//叉乘 this X input_vector
	Bezier_3Dvector cross_multiply(Bezier_3Dvector input_vector)
	{
		float new_dx = dy * input_vector.dz - dz * input_vector.dy;
		float new_dy = dz * input_vector.dx - dx * input_vector.dz;
		float new_dz = dx * input_vector.dy - dy * input_vector.dx;
		return  Bezier_3Dvector(new_dx, new_dy, new_dz);
	}

	//点乘 this * input_vector
	float dot_multiply(Bezier_3Dvector input_vector)
	{
		return dx * input_vector.dx + dy * input_vector.dy + dz * input_vector.dz;
	}

	//获得向量本身的长度
	float get_length()
	{
		return sqrtf(powf(dx, 2) + powf(dy, 2) + powf(dz, 2));
	}

	//对向量归一化
	void normalized()
	{
		float dir_len = get_length();
		if (dir_len > 1e-4)
		{
			dx /= dir_len;
			dy /= dir_len;
			dz /= dir_len;
		}
	}
};

//绘制Bezier曲线
void DrawBezierCurve(std::vector<my_3D_point_coord> view_3D_points)
{
	// 确保我们有4个控制点
	if (view_3D_points.size() != 4)
	{
		return;
	}

	// 采样贝塞尔曲线的t值，这里取100个点
	int num_samples = 200;

	glBegin(GL_POINTS);  // 启动绘制点的模式

	// 计算每个t值对应的曲线上的点
	for (int i = 0; i <= num_samples; ++i)
	{
		float t = i / (double)num_samples;  // t的范围是从0到1

		// 计算贝塞尔曲线上的点
		float u = 1.0 - t;
		float b0 = u * u * u;
		float b1 = 3 * u * u * t;
		float b2 = 3 * u * t * t;
		float b3 = t * t * t;

		// 计算贝塞尔曲线坐标
		float x = b0 * view_3D_points[0].x + b1 * view_3D_points[1].x + b2 * view_3D_points[2].x + b3 * view_3D_points[3].x;
		float y = b0 * view_3D_points[0].y + b1 * view_3D_points[1].y + b2 * view_3D_points[2].y + b3 * view_3D_points[3].y;
		float z = b0 * view_3D_points[0].z + b1 * view_3D_points[1].z + b2 * view_3D_points[2].z + b3 * view_3D_points[3].z;

		// 绘制计算出来的点
		glVertex3f(x, y, z);
	}

	glEnd();  // 结束绘制点的模式
}




// 三次贝塞尔基函数
double CubicBezierBasis(double t, int i)
{
	switch (i) {
	case 0: return (1 - t) * (1 - t) * (1 - t);
	case 1: return 3 * t * (1 - t) * (1 - t);
	case 2: return 3 * t * t * (1 - t);
	case 3: return t * t * t;
	default: return 0.0;
	}
}
// 计算贝塞尔曲面上的一个点
my_3D_point_coord ComputeBezierSurfacePoint(const std::vector<std::vector<my_3D_point_coord>>& control_points, double u, double v)
{
	my_3D_point_coord point = { 0.0, 0.0, 0.0 };

	// 计算 u 和 v 对应的贝塞尔基函数
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			double Bu = CubicBezierBasis(u, i);  // 计算 u 方向上的贝塞尔基函数
			double Bv = CubicBezierBasis(v, j);  // 计算 v 方向上的贝塞尔基函数
			point.x += Bu * Bv * control_points[i][j].x;
			point.y += Bu * Bv * control_points[i][j].y;
			point.z += Bu * Bv * control_points[i][j].z;
		}
	}

	return point;
}
//绘制Bezier曲面
void DrawBezierSurface(std::vector<std::vector<my_3D_point_coord>> view_3D_points)
{
	// 确保控制点网格是 4x4
	if (view_3D_points.size() != 4 || view_3D_points[0].size() != 4)
	{
		return;
	}

	//glBegin(GL_QUADS);  // 绘制四边形
	glBegin(GL_POINTS);
	// 采样参数 u 和 v，分别从 0 到 1
	int num_samples = 100;  // 采样的点数，决定曲面的细腻程度

	// 遍历网格来生成四边形
	for (int i = 0; i < num_samples - 1; ++i) {
		for (int j = 0; j < num_samples - 1; ++j) {
			// 计算 u 和 v 对应的贝塞尔曲面上的点
			float u1 = i / (float)(num_samples - 1);
			float v1 = j / (float)(num_samples - 1);
			float u2 = (i + 1) / (float)(num_samples - 1);
			float v2 = (j + 1) / (float)(num_samples - 1);

			// 计算四个顶点
			my_3D_point_coord p1 = ComputeBezierSurfacePoint(view_3D_points, u1, v1);
			my_3D_point_coord p2 = ComputeBezierSurfacePoint(view_3D_points, u2, v1);
			my_3D_point_coord p3 = ComputeBezierSurfacePoint(view_3D_points, u2, v2);
			my_3D_point_coord p4 = ComputeBezierSurfacePoint(view_3D_points, u1, v2);

			// 绘制四边形的四个顶点
			glVertex3f(p1.x, p1.y, p1.z);
			glVertex3f(p2.x, p2.y, p2.z);
			glVertex3f(p3.x, p3.y, p3.z);
			glVertex3f(p4.x, p4.y, p4.z);
		}
	}

	glEnd();  // 结束绘制四边形
}
//void DrawBezierSurface(std::vector<std::vector<my_3D_point_coord>> view_3D_points)
//{
//	// 确保控制点网格是 4x4
//	if (view_3D_points.size() != 4 || view_3D_points[0].size() != 4)
//	{
//		return;
//	}
//
//	glBegin(GL_QUADS);  // 绘制四边形
//
//	// 采样参数 u 和 v，分别从 0 到 1
//	int num_samples = 80;  // 采样的点数，决定曲面的细腻程度
//
//	for (int i = 0; i < num_samples; ++i) {
//		for (int j = 0; j < num_samples; ++j) {
//			float u = i / (double)(num_samples - 1);
//			float v = j / (double)(num_samples - 1);
//
//			// 计算 u 和 v 对应的贝塞尔曲面上的点
//			my_3D_point_coord point = ComputeBezierSurfacePoint(view_3D_points, u, v);
//
//			// 绘制该点
//			glVertex3f(point.x, point.y, point.z);
//		}
//	}
//
//	glEnd();  // 结束绘制四边形
//}
// 计算三次B样条曲线上的一个点

my_3D_point_coord ComputeBSplinePoint(const std::vector<my_3D_point_coord>& control_points, double t)
{
	my_3D_point_coord point = { 0.0, 0.0, 0.0 };

	// 使用三次B样条基函数进行插值
	double B0 = (1 - t) * (1 - t) * (1 - t) / 6.0;
	double B1 = (3 * t * t * t - 6 * t * t + 4) / 6.0;
	double B2 = (-3 * t * t * t + 3 * t * t + 3 * t + 1) / 6.0;
	double B3 = t * t * t / 6.0;

	// 计算曲线上的点
	point.x = B0 * control_points[0].x + B1 * control_points[1].x + B2 * control_points[2].x + B3 * control_points[3].x;
	point.y = B0 * control_points[0].y + B1 * control_points[1].y + B2 * control_points[2].y + B3 * control_points[3].y;
	point.z = B0 * control_points[0].z + B1 * control_points[1].z + B2 * control_points[2].z + B3 * control_points[3].z;

	return point;
}
//绘制三次B样条曲线
void Draw_B3curves(std::vector<my_3D_point_coord> view_3D_points)
{
	// 确保控制点有 4 个
	if (view_3D_points.size() != 4) {
		return;
	}

	glBegin(GL_POINTS);  // 绘制点

	// 采样参数 t，取值范围从 0 到 1
	int num_samples = 200;  // 控制曲线的平滑度

	for (int i = 0; i <= num_samples; ++i) {
		double t = i / (double)num_samples;

		// 计算曲线上的点
		my_3D_point_coord point = ComputeBSplinePoint(view_3D_points, t);

		// 绘制该点
		glVertex3f(point.x, point.y, point.z);
	}

	glEnd();  // 结束绘制点
}


// 计算 B样条曲面上的一个点
my_3D_point_coord ComputeBSplineSurfacePoint(const std::vector<std::vector<my_3D_point_coord>>& control_points, double u, double v)
{
	my_3D_point_coord point = { 0.0, 0.0, 0.0 };

	// 计算 u 方向上的点
	std::vector<my_3D_point_coord> u_points(4);
	for (int i = 0; i < 4; ++i) {
		u_points[i] = ComputeBSplinePoint(control_points[i], u);
	}

	// 使用 v 方向上的 B样条基函数对 u_points 插值
	point = ComputeBSplinePoint(u_points, v);

	return point;
}
//绘制三次B样条曲面
void Draw_B3Surface(std::vector<std::vector<my_3D_point_coord>> control_points)
{
	// 确保控制点网格是 4x4
	if (control_points.size() != 4 || control_points[0].size() != 4)
	{
		return;
	}

	//glBegin(GL_QUADS);  // 绘制四边形
	glBegin(GL_POINTS);
	int num_samples = 100;  // 采样的点数，决定曲面的细腻程度

	// 遍历网格来生成四边形
	for (int i = 0; i < num_samples - 1; ++i) {
		for (int j = 0; j < num_samples - 1; ++j) {
			// 计算 u 和 v 对应的 B样条曲面上的点
			double u1 = i / (double)(num_samples - 1);
			double v1 = j / (double)(num_samples - 1);
			double u2 = (i + 1) / (double)(num_samples - 1);
			double v2 = (j + 1) / (double)(num_samples - 1);

			// 计算四个顶点
			my_3D_point_coord p1 = ComputeBSplineSurfacePoint(control_points, u1, v1);
			my_3D_point_coord p2 = ComputeBSplineSurfacePoint(control_points, u2, v1);
			my_3D_point_coord p3 = ComputeBSplineSurfacePoint(control_points, u2, v2);
			my_3D_point_coord p4 = ComputeBSplineSurfacePoint(control_points, u1, v2);

			// 绘制四边形的四个顶点
			glVertex3f(p1.x, p1.y, p1.z);
			glVertex3f(p2.x, p2.y, p2.z);
			glVertex3f(p3.x, p3.y, p3.z);
			glVertex3f(p4.x, p4.y, p4.z);
		}
	}

	glEnd();  // 结束绘制四边形
}
//用于存放鼠标点击获得的三维空间中的点
std::vector<my_3D_point_coord> view_3D_points;
bool drawing = false; //是否开始绘制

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

		glColor3f(0.0, 0.0, 1.0);//兰色z轴
		glVertex3f(0.0, 0.0, nearplane_height);
		glVertex3f(0.0, 0.0, -nearplane_height);
	glEnd();
}
struct my_3D_point_coord matrix_multiply_vector(float matrix[][4], struct my_3D_point_coord input_v)
{
	struct my_3D_point_coord translated_v;
	translated_v.x = matrix[0][0] * input_v.x + matrix[0][1] * input_v.y + matrix[0][2] * input_v.z + matrix[0][3] * input_v.ratio;
	translated_v.y = matrix[1][0] * input_v.x + matrix[1][1] * input_v.y + matrix[1][2] * input_v.z + matrix[1][3] * input_v.ratio;
	translated_v.z = matrix[2][0] * input_v.x + matrix[2][1] * input_v.y + matrix[2][2] * input_v.z + matrix[2][3] * input_v.ratio;
	translated_v.ratio = matrix[3][0] * input_v.x + matrix[3][1] * input_v.y + matrix[3][2] * input_v.z + matrix[3][3] * input_v.ratio;
	return translated_v;
}
std::vector<std::vector<my_3D_point_coord>> perspective_projection_homogeneous_freepoints(const std::vector<std::vector<my_3D_point_coord>>& control_points, int near_plane) {
	// 定义透视投影矩阵
	float projection_matrix[4][4];
	memset(projection_matrix, 0, sizeof(projection_matrix));
	projection_matrix[0][0] = 1.0f;
	projection_matrix[1][1] = 1.0f;
	projection_matrix[3][3] = 1.0f;
	projection_matrix[3][2] = -1.0f / near_plane;

	// 创建一个新的容器来存储投影后的点
	std::vector<std::vector<my_3D_point_coord>> projected_points = control_points;

	// 对每个控制点进行投影
	for (auto& row : projected_points) {
		for (auto& point : row) {
			// 将点转换为齐次坐标
			my_3D_point_coord input_v = point;
			input_v.x = point.x;
			input_v.y = point.y;
			input_v.z = point.z;
			input_v.ratio = 1.0;

			// 应用透视投影矩阵
			my_3D_point_coord projected_point = matrix_multiply_vector(projection_matrix, input_v);

			// 还原齐次坐标，得到投影后的 3D 坐标
			if (projected_point.ratio != 1 && projected_point.ratio != 0) {
				projected_point.x /= (projected_point.ratio / 1);
				projected_point.y /= (projected_point.ratio / 1);
				//projected_point.z = input_v.z; // 保留原来的z值
				projected_point.ratio = 1.0;
			}

			// 更新投影后的坐标
			point.x = projected_point.x;
			point.y = projected_point.y;
			point.z = projected_point.z;
		}
	}

	// 返回新的容器
	return projected_points;
}

void xz_my_traslate_homogeneous_freepoints(std::vector<std::vector<my_3D_point_coord>>& control_points, float theta, char k)
{
	// 装配生成旋转矩阵
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(translate_matrix));
	for (int i = 0; i < 4; ++i) {
		translate_matrix[i][i] = 1;  // 对角线赋值为1
	}

	// 根据旋转轴选择旋转矩阵
	if (k == 'x' || k == 'X') {  // 绕 X 轴旋转
		translate_matrix[1][1] = cos(theta);
		translate_matrix[1][2] = -sin(theta);
		translate_matrix[2][1] = sin(theta);
		translate_matrix[2][2] = cos(theta);
	}
	if (k == 'y' || k == 'Y') {  // 绕 Y 轴旋转
		translate_matrix[0][0] = cos(theta);
		translate_matrix[2][0] = -sin(theta);
		translate_matrix[0][2] = sin(theta);
		translate_matrix[2][2] = cos(theta);
	}
	if (k == 'z' || k == 'Z') {  // 绕 Z 轴旋转
		translate_matrix[0][0] = cos(theta);
		translate_matrix[1][0] = sin(theta);
		translate_matrix[0][1] = -sin(theta);
		translate_matrix[1][1] = cos(theta);
	}

	// 遍历 control_points 中的每个顶点并进行旋转
	for (auto& row : control_points) {
		for (auto& point : row) {
			// 转换为齐次坐标 (x, y, z, 1)
			my_3D_point_coord input_v = point;
			input_v.x = point.x;
			input_v.y = point.y;
			input_v.z = point.z;

			// 使用矩阵乘法来旋转点
			input_v = matrix_multiply_vector(translate_matrix, input_v);

			// 更新旋转后的坐标
			point.x = input_v.x;
			point.y = input_v.y;
			point.z = input_v.z;
			//printf("%f %f %f \n", point.x, point.y, point.z);
		}
	}
}
//绘制内容

std::vector<std::vector<my_3D_point_coord>> control_points = {
{ {0.0, 40, 0.0,1}, {0, 0, 0,1}, {0, 0, 30,1}, {0, 0, 60,1} },
{ {20.0, 40, -4.0,1}, {20, 5, 0,1}, {20, 3, 30,1}, {20, 0, 60,1} },
{ {40.0, 40, 0.0,1}, {40, 0, 0,1}, {40, 6, 30,1}, {40, 0, 60.0,1} },
{ {60.0, 40, 0.0,1}, {60, 0, 0,1}, {60, 0, 30,1}, {60.0, 0.0, 60.0,1}}
};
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
void display(void)
{
	glClearColor(1.f, 1.f, 1.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);// 

	draw_coordinate(); 
	 
	//绘制控制多边形
	glColor3f(0, 0, 0);
	//
	int max_point_index = view_3D_points.size() - 1;
	//glBegin(GL_POINTS);
	//    glPointSize(15);
	//	for (int pindex = 0; pindex <= max_point_index; pindex++)
	//	{
	//		glVertex3f(view_3D_points[pindex].x, view_3D_points[pindex].y, view_3D_points[pindex].z);
	//	}
	//glEnd();

	//glBegin(GL_LINES);		
	//	for (int pindex = 0; pindex < max_point_index; pindex++)
	//	{
	//		glVertex3f(view_3D_points[pindex].x, view_3D_points[pindex].y, view_3D_points[pindex].z);
	//		glVertex3f(view_3D_points[pindex+1].x, view_3D_points[pindex+1].y, view_3D_points[pindex+1].z);
	//	}	 
	//glEnd();

	//std::vector<std::vector<my_3D_point_coord>> control_points = {
	//{ {0.0, 40.0, 0.0}, {0.0, 40.0, 0.0}, {25.98, 0.0, 15.0}, {51.96, 0.0, 30.0} },   // 第一组点
	//{ {4.535, 40.0, -19.32}, {10.0, 5.0, -17.32}, {25.98, 3.0, -2.32}, {51.96, 0.0, 7.32} }, // 第二组点
	//{ {40.0, 40.0, 0.0}, {40.0, 0.0, 0.0}, {51.96, 0.0, 30.0}, {51.96, 0.0, 60.0} },   // 第三组点
	//{ {60.0, 40.0, 0.0}, {60.0, 0.0, 0.0}, {51.96, 0.0, 30.0}, {51.96, 0.0, 60.0} }    // 第四组点
	//};
	
	
	glBegin(GL_POINTS);
	for (int i = 0; i < 4; i++)
	{
		//DDA(control_points[i*4][0].x,control_points[i*4][0].y,)
	}
	glEnd();
	glColor3f(0, 0, 0);
	glBegin(GL_LINES); 
	for (size_t i = 0; i < control_points.size(); ++i) {
		for (size_t j = 0; j < control_points[i].size(); ++j) {
			// 获取当前点
			my_3D_point_coord& point = control_points[i][j];

			// 画出与右侧的点连接（水平连接）
			if (j < control_points[i].size() - 1) {
				my_3D_point_coord& next_point = control_points[i][j + 1];
				glVertex3f(point.x, point.y, point.z);
				glVertex3f(next_point.x, next_point.y, next_point.z);
			}

			// 画出与下方的点连接（垂直连接）
			if (i < control_points.size() - 1) {
				my_3D_point_coord& next_row_point = control_points[i + 1][j];
				glVertex3f(point.x, point.y, point.z);
				glVertex3f(next_row_point.x, next_row_point.y, next_row_point.z);
			}
		}
	}
	glEnd();  // 结束绘制
	std::vector<std::vector<my_3D_point_coord>> projectcontrol_points;
	projectcontrol_points=perspective_projection_homogeneous_freepoints(control_points, nearplane_distance);
	
	//for (auto& row :control_points) {
	//	for (auto& point : row) {
	//		printf("%f %f %f \n", point.x, point.y, point.z);
	//	}
	//}
	glColor3f(0.0, 0.0, 1.0);
	DrawBezierSurface(projectcontrol_points);
	//DrawBezierSurface(control_points);
	if (drawing == true)
	{
		glColor3f(1, 0, 0);
		//drawing = false; //只绘制一次
	} 
	glutSwapBuffers();
}

///////////////////////////////////////////////////////////////////////////////////////////
//键盘交互事件
void keyboard(unsigned char key, int x, int y)
{
	switch (key)
	{
	case 'z'://打开Zbuffer深度测试
	case 'Z':
	{
		glEnable(GL_DEPTH_TEST);  // 打开深度缓冲测试
		glDepthFunc(GL_LESS);   // 判断遮挡关系时，离视点近的物体遮挡离视点远的物体 
		glutPostRedisplay();
		break;
	}
	case 'c'://关闭Zbuffer深度测试
	case 'C':
	{
		glDisable(GL_DEPTH_TEST);  // 打开深度缓冲测试 
		glutPostRedisplay();
		break;
	}
	case 'd':
	case 'D':
	{
		drawing = true;
		glutPostRedisplay();
		break;
	}
	case 27:
		exit(0);
		break;
	}
} 

//投影方式、modelview方式设置
void reshape(int w, int h)
{
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);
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

	//gluLookAt(-1, 1, 1, 0, 0, 0, 0, 1, 0);
}

//获取鼠标点在视点坐标系下的位置
void Get3DViewpos(int x, int y, my_3D_point_coord* pp) 
{
	GLint viewport[4];
	GLdouble modelview[16];
	GLdouble projection[16];
	GLfloat winX, winY, winZ;
	GLdouble object_x, object_y, object_z;
	int mouse_x = x;
	int mouse_y = y;
	glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
	glGetDoublev(GL_PROJECTION_MATRIX, projection);
	glGetIntegerv(GL_VIEWPORT, viewport);

	winX = (float)mouse_x;
	winY = (float)viewport[3] - (float)mouse_y - 1.0f;
	glReadBuffer(GL_BACK);
	glReadPixels(mouse_x, int(winY), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);
	gluUnProject((GLdouble)winX, (GLdouble)winY, (GLdouble)winZ, modelview, projection, viewport, &object_x, &object_y, &object_z);
	pp->x = object_x;
	pp->y = object_y;
	pp->z = object_z;
}
 
//鼠标交互事件
void mouse(int button, int state, int x, int y)
{
	switch (button)
	{
	case GLUT_LEFT_BUTTON:
		if (state == GLUT_DOWN)
		{
			xz_my_traslate_homogeneous_freepoints(control_points, 3.14 / 180 * 30, 'x');
			glutPostRedisplay();
		}
		break;
	case GLUT_MIDDLE_BUTTON:
		if (state == GLUT_DOWN)
		{
			xz_my_traslate_homogeneous_freepoints(control_points, 3.14 / 180 * 30, 'z');
			glutPostRedisplay();
		}
		break;
	case GLUT_RIGHT_BUTTON:
		if (state == GLUT_DOWN)
		{
			xz_my_traslate_homogeneous_freepoints(control_points, 3.14 / 180 * 30, 'y');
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
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);// 
	glutInitWindowSize(nearplane_width, nearplane_height);
	glutInitWindowPosition(100, 100);
	glutCreateWindow("Freeform");
 
	glutReshapeFunc(reshape);
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutMouseFunc(mouse);
	glutMainLoop();
	return 0;
}



