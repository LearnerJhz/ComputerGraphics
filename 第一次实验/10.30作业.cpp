#define GLUT_DISABLE_ATEXIT_HACK
#include "GLUT.H"
#include <math.h>
#include <string.h> 

#define ZVALUE 20.0f

int w_width = 600; //视口、窗口的宽度
int w_height = 600; //视口、窗口的高度
int k = 0;

//自定义欧氏平面点和向量
struct my_v_inhomogeneous
{
	double x;
	double y;
};

//齐次坐标下的点和向量
struct my_v_homogeneous
{
	double x;
	double y;
	int ratio;
};
 
//多边形顶点坐标
//每条边都是直线
struct my_v_inhomogeneous rectangle[4];
struct my_v_inhomogeneous circle[1];
struct my_v_inhomogeneous tuo[1];

//初始化正方形顶点坐标
void init(void)
{
    rectangle[0].x = 10;
	rectangle[0].y = 10;

	rectangle[1].x = 90;
	rectangle[1].y = 10;

	rectangle[2].x = 90;
	rectangle[2].y = 50;

	rectangle[3].x = 10;
	rectangle[3].y = 50;

	circle[0].x = 10;
	circle[0].y = 50;

	tuo[0].x = 50;
    tuo[0].y = 50;
}

//绘制坐标系
void draw_coordinate()
{
	glBegin(GL_LINES);
		glColor3f(1.0, 0.0, 0.0); //设置接下来显示的颜色
		glVertex2f(w_width, 0.0);
		glVertex2f(-w_width, 0.0);

		glColor3f(0.0, 1.0, 0.0);
		glVertex2f(0.0, w_height);
		glVertex2f(0.0, -w_height);
	glEnd();
}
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
void yuan(int x0, int  y0, int r)
{
	double pi = 3.1415926;
	double a = 3.1415926 / 18000;
	double t = 0, xf = x0, yf = y0 + r;
	while (t < pi * 2)
	{
		int xr = (floor)(xf + 0.5);
		int yr = (floor)(yf + 0.5);
		glVertex2i(xr, yr);
		xf = r * sin(t) + x0;
		yf = r * cos(t) + y0;
		t += a;
	}
}
void Midcircle(int x0, int y0, int r)
{
	int xi = 0,yi = r;
	int d = 1 - r;
	while (xi <= yi)
	{
		glVertex2i(xi + x0, yi + y0);//1象限
		glVertex2i(yi + x0, xi + y0);//1
		glVertex2i(xi + x0, -yi + y0);//2
		glVertex2i(yi + x0, -xi + y0);//2
		glVertex2i(-xi + x0, -yi + y0);//3
		glVertex2i(-yi + x0, -xi + y0);//3
		glVertex2i(-xi + x0, yi + y0);//4
		glVertex2i(-yi + x0, xi + y0);//4
		if (d > 0)
		{
			d = d + 2 * (xi - yi) + 5;
			yi = yi - 1;
		}
		else
		{
			d = d + 2 * xi + 3;
		}
		xi++;
	}
}
void Bresen_tuo(int x0, int y0, int a, int b, double theta)//zuoduandian px py
{
	int xi = 0, yi = b;
	double d = b * b - a * a * b + 0.25 * a * a;
	while (b * b * (xi + 1) < a * a * (yi - 0.5))//斜率<|1|
	{
		double xii = cos(theta) * xi - sin(theta) * yi;
		double yii = sin(theta) * xi + cos(theta) * yi;
		glVertex2i(xii + x0, yii + y0);//1象限
		//glVertex2i(xi + x0, -yi + y0);//4
		//glVertex2i(-xi + x0, -yi + y0);//3
		glVertex2i(cos(theta) *(-xi) - sin(theta) * yi + x0, sin(theta) *(-xi) + cos(theta) * yi + y0);//2
		if (d <= 0)
		{
			d = d + b * b * (2 * xi + 3);
		}
		else
		{
			d = d + b * b * (2 * xi + 3) + a * a * (2 - 2 * yi);
			yi -= 1;
		}
		xi++;
	}
	d = b * b * (xi + 0.5) * (xi + 0.5) + a * a * (yi - 1) * (yi - 1) - a * a * b * b;
	while (yi >= 0)
	{
		double xii = cos(theta) * xi - sin(theta) * yi;
		double yii = sin(theta) * xi + cos(theta) * yi;
		glVertex2i(xii + x0, yii + y0);//1象限
		//glVertex2i(xi + x0, -yi + y0);//4
		//glVertex2i(-xi + x0, -yi + y0);//3
		glVertex2i(cos(theta) * (-xi) - sin(theta) * yi + x0, sin(theta) * (-xi) + cos(theta) * yi + y0);//2
		if (d <= 0)
		{
			d += b * b * (2 * xi + 2) + a * a * (-2 * yi + 3);
			xi++;
		}
		else
		{
			d += a * a * (-2 * yi + 3);
		}
		yi--;
	}
}

//绘制内容
void display(void)
{   	
	glClearColor(1.f, 1.f, 1.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	draw_coordinate(); //绘制坐标系
	
	
	//绘制多边形,默认顶点之间通过直线段相连
	/*glBegin(GL_POLYGON); //GL_LINE_LOOP
		for(int vIndex = 0;vIndex<3;vIndex ++)
		{		
			glVertex2i(rectangle[vIndex].x,rectangle[vIndex].y);
			glVertex2i(rectangle[vIndex+1].x,rectangle[vIndex+1].y); 
		}
	glEnd();*/

	//加黑多边形绘制边框
	glColor3f(0, 0, 0);
	glBegin(GL_POINTS);
	DDA(rectangle[0].x, rectangle[0].y, rectangle[1].x, rectangle[1].y);
	DDA(rectangle[0].x, rectangle[0].y, rectangle[3].x, rectangle[3].y);
	DDA(rectangle[1].x, rectangle[1].y, rectangle[2].x, rectangle[2].y);
	//DDA(rectangle[3].x, rectangle[3].y, rectangle[2].x, rectangle[2].y);
	Midcircle(circle[0].x, circle[0].y, 20);
	Bresen_tuo(tuo[0].x, tuo[0].y, 40, 20, 3.14 / 12 * (k++));
	glutSwapBuffers();
}
 
//////////////////////////////////////////////非齐次平移变换-所需函数//////////////////////////////////////////////
/*void my_traslate_inhomogeneous(struct my_v_inhomogeneous* polygon, int polygon_vertex_count, double xa)//xa是角度
{
	for (int vIndex = 0;vIndex<polygon_vertex_count;vIndex++)
	{
		double tx = polygon[vIndex].x * cos(xa) - polygon[vIndex].y * sin(xa); //旋转后的x
		double ty = polygon[vIndex].x * sin(xa) + polygon[vIndex].y * cos(xa); //旋转后的y
		polygon[vIndex].x = tx;
		polygon[vIndex].y = ty;
	}
} */
////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////齐次平移变换-所需函数//////////////////////////////////////////////
//矩阵向量相乘
struct my_v_homogeneous matrix_multiply_vector(double matrix[][3], struct my_v_homogeneous input_v)
{
	struct my_v_homogeneous translated_v;
	translated_v.x = matrix[0][0] * input_v.x + matrix[0][1] * input_v.y + matrix[0][2] * 1;
	translated_v.y = matrix[1][0] * input_v.x + matrix[1][1] * input_v.y + matrix[1][2] * 1;
	translated_v.ratio = matrix[2][0] * input_v.x + matrix[2][1] * input_v.y + matrix[2][2] * 1;
	return translated_v;
}

//齐次xuanzhaun变换
void my_traslate_homogeneous(struct my_v_inhomogeneous* polygon, int polygon_vertex_count, double xa)//xa 角度
{
	//装配生成xuanzhuan矩阵 
	double translate_matrix[3][3];
	memset(translate_matrix, 0, sizeof(double) * 9);
	translate_matrix[2][2] = 1;
	translate_matrix[0][0] = cos(xa);
	translate_matrix[0][1] = -sin(xa);
	translate_matrix[1][0] = sin(xa);
	translate_matrix[1][1] = cos(xa);
	 
	//遍历并平移多边形每个顶点
	for (int vIndex = 0; vIndex<polygon_vertex_count; vIndex++)
	{
		struct my_v_homogeneous input_v;
		input_v.x = polygon[vIndex].x;
		input_v.y = polygon[vIndex].y;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); //xuanzhuan矩阵作用到每个顶点
		polygon[vIndex].x = input_v.x;
		polygon[vIndex].y = input_v.y;
	}
}

void move_my_traslate_homogeneous(struct my_v_inhomogeneous* polygon, int polygon_vertex_count, int x0, int  y0)
{
	double translate_matrix[3][3];
	memset(translate_matrix, 0, sizeof(double) * 9);
	translate_matrix[2][2] = 1;
	translate_matrix[0][2] = x0;
	translate_matrix[0][0] = 1;
	translate_matrix[1][2] = y0;
	translate_matrix[1][1] = 1;

	for (int vIndex = 0; vIndex < polygon_vertex_count; vIndex++)
	{
		struct my_v_homogeneous input_v;
		input_v.x = polygon[vIndex].x;
		input_v.y = polygon[vIndex].y;
		input_v.ratio = 1;
		input_v = matrix_multiply_vector(translate_matrix, input_v); //xuanzhuan矩阵作用到每个顶点
		polygon[vIndex].x = input_v.x;
		polygon[vIndex].y = input_v.y;
	}
}
///////////////////////////////////////////////////////////////////////////////////////////
//键盘交互事件
void keyboard(unsigned char key, int x, int y)
{
	switch (key)
	{
	case 'w':
	case 'W':
	{
		//my_traslate_inhomogeneous(rectangle, 4, 0, 1);//向Y轴正方向移动1个单元
		//my_traslate_homogeneous(rectangle, 4, 0, 1);//向Y轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 's':
	case 'S':
	{
		//my_traslate_inhomogeneous(rectangle, 4, 0, -1);//向Y轴负方向移动1个单元
		//my_traslate_homogeneous(rectangle, 4, 0, -1);//向Y轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'a':
	case 'A':
	{
		//my_traslate_inhomogeneous(rectangle, 4, -1, 0);//向X轴负方向移动1个单元
		//my_traslate_homogeneous(rectangle, 4, -1, 0);//向X轴负方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'd':
	case 'D':
	{
		//my_traslate_inhomogeneous(rectangle, 4, 1, 0);//向X轴正方向移动1个单元
		//my_traslate_homogeneous(rectangle, 4, 1, 0); //向X轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 27:
		exit(0);
		break;
	}
}

//鼠标交互事件
void mouse(int button, int state, int x, int y)
{
	switch (button) 
	{
	case GLUT_LEFT_BUTTON:
		if (state == GLUT_DOWN) 
		{ 
			//my_traslate_inhomogeneous(rectangle, 4, 1, 1); //沿X和Y轴正方向同时移动1个单元
			move_my_traslate_homogeneous(tuo, 1, -circle[0].x, -circle[0].y);
			my_traslate_homogeneous(tuo, 1, 3.14 / 12);     //矩形绕着圆转
			move_my_traslate_homogeneous(tuo, 1, circle[0].x, circle[0].y);
			move_my_traslate_homogeneous(rectangle, 4, -circle[0].x, -circle[0].y);
			my_traslate_homogeneous(rectangle, 4, 3.14/12);     //矩形绕着圆转
			move_my_traslate_homogeneous(rectangle, 4, circle[0].x, circle[0].y);
			glutPostRedisplay();
		}
		break;
	case GLUT_RIGHT_BUTTON:
		if (state == GLUT_DOWN) 
		{ 
			//my_traslate_inhomogeneous(rectangle, 4, -1, -1); //沿X和Y轴负方向同时移动1个单元

			move_my_traslate_homogeneous(circle, 1, 0, 0);
			my_traslate_homogeneous(circle, 1, 3.14/12);//圆转
			move_my_traslate_homogeneous(circle, 1, 0, 0);
			move_my_traslate_homogeneous(tuo, 1, 0, 0);
			my_traslate_homogeneous(tuo, 1, 3.14 / 12);     //椭圆转
			move_my_traslate_homogeneous(tuo, 1, 0,0);
			move_my_traslate_homogeneous(rectangle, 4, 0, 0);
			my_traslate_homogeneous(rectangle, 4, 3.14 / 12);     //矩形转
			move_my_traslate_homogeneous(rectangle, 4, 0, 0);
			glutPostRedisplay();
		}
		break;
	default:
		break;
	}
}

//投影方式、modelview方式设置
void reshape(int w, int h)
{   
	glViewport(0, 0, (GLsizei) w, (GLsizei) h);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	/*if (w <= h) 
		glOrtho(-16.0, 16.0, -16.0*(GLfloat)h/(GLfloat)w, 16.0*(GLfloat)h/(GLfloat)w,
		-ZVALUE, ZVALUE);
	else
		glOrtho(-16.0*(GLfloat)h/(GLfloat)w, 16.0*(GLfloat)h/(GLfloat)w, -16.0, 16.0,
		-ZVALUE, ZVALUE);*/

	if (w <= h)
		glOrtho(-0.5 * w_width, 0.5 * w_width, -0.5 * w_height * (GLfloat)w_height / (GLfloat)w_width, 0.5 * w_height * (GLfloat)w_height / (GLfloat)w_width,
			-ZVALUE, ZVALUE);
	else
		glOrtho(-0.5 * w_width, 0.5 * w_width, -0.5 * w_height * (GLfloat)w_width / (GLfloat)w_height, 0.5 * w_height * (GLfloat)w_width / (GLfloat)w_height,
			-ZVALUE, ZVALUE);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

//主调函数
int main(int argc, char **argv)
{
   glutInit(&argc, argv);
   glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
   glutInitWindowSize(w_width, w_height);
   glutInitWindowPosition(100, 100);
   glutCreateWindow("平移变换");

   init();

   glutReshapeFunc(reshape);
   glutDisplayFunc(display);
   glutKeyboardFunc (keyboard);
   glutMouseFunc(mouse);
   glutMainLoop();
   return 0;
}

 
