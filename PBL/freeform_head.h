#pragma once
#include <math.h> 

//三维空间中的点坐标

typedef struct Vertexx
{
    float x;
    float y;
    float z;
	float ratio = 1;
}Vertexx;
 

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
	Bezier_3Dvector(Vertexx start, Vertexx end)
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
void DrawBezierCurve(std::vector<Vertexx> view_3D_points)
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
Vertexx ComputeBezierSurfacePoint(const std::vector<std::vector<Vertexx>>& control_points, double u, double v)
{
	Vertexx point = { 0.0, 0.0, 0.0 };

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
void DrawBezierSurface(std::vector<std::vector<Vertexx>> view_3D_points)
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
			Vertexx p1 = ComputeBezierSurfacePoint(view_3D_points, u1, v1);
			Vertexx p2 = ComputeBezierSurfacePoint(view_3D_points, u2, v1);
			Vertexx p3 = ComputeBezierSurfacePoint(view_3D_points, u2, v2);
			Vertexx p4 = ComputeBezierSurfacePoint(view_3D_points, u1, v2);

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

Vertexx ComputeBSplinePoint(const std::vector<Vertexx>& control_points, double t)
{
	Vertexx point = { 0.0, 0.0, 0.0 };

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
void Draw_B3curves(std::vector<Vertexx> view_3D_points)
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
		Vertexx point = ComputeBSplinePoint(view_3D_points, t);

		// 绘制该点
		glVertex3f(point.x, point.y, point.z);
	}

	glEnd();  // 结束绘制点
}


// 计算 B样条曲面上的一个点
Vertexx ComputeBSplineSurfacePoint(const std::vector<std::vector<Vertexx>>& control_points, double u, double v)
{
	Vertexx point = { 0.0, 0.0, 0.0 };

	// 计算 u 方向上的点
	std::vector<Vertexx> u_points(4);
	for (int i = 0; i < 4; ++i) {
		u_points[i] = ComputeBSplinePoint(control_points[i], u);
	}

	// 使用 v 方向上的 B样条基函数对 u_points 插值
	point = ComputeBSplinePoint(u_points, v);

	return point;
}
//绘制三次B样条曲面
void Draw_B3Surface(std::vector<std::vector<Vertexx>> control_points)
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
			Vertexx p1 = ComputeBSplineSurfacePoint(control_points, u1, v1);
			Vertexx p2 = ComputeBSplineSurfacePoint(control_points, u2, v1);
			Vertexx p3 = ComputeBSplineSurfacePoint(control_points, u2, v2);
			Vertexx p4 = ComputeBSplineSurfacePoint(control_points, u1, v2);

			// 绘制四边形的四个顶点
			glVertex3f(p1.x, p1.y, p1.z);
			glVertex3f(p2.x, p2.y, p2.z);
			glVertex3f(p3.x, p3.y, p3.z);
			glVertex3f(p4.x, p4.y, p4.z);
		}
	}

	glEnd();  // 结束绘制四边形
}
//void Draw_B3Surface(std::vector<std::vector<my_3D_point_coord>> control_points)
//{
//	// 确保控制点网格是 4x4
//	if (control_points.size() != 4 || control_points[0].size() != 4)
//	{
//		return;
//	}
//
//	glBegin(GL_QUADS);  // 绘制四边形
//
//	int num_samples = 10;  // 采样的点数
//
//	for (int i = 0; i < num_samples; ++i) {
//		for (int j = 0; j < num_samples; ++j) {
//			double u = i / (double)(num_samples - 1);
//			double v = j / (double)(num_samples - 1);
//
//			// 计算 u 和 v 对应的 B样条曲面上的点
//			my_3D_point_coord point = ComputeBSplineSurfacePoint(control_points, u, v);
//
//			// 绘制该点
//			glVertex3f(point.x, point.y, point.z);
//		}
//	}
//
//	glEnd();  // 结束绘制四边形
//}



