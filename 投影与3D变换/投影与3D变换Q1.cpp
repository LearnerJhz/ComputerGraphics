//按xyz分别绕xyz转动，按下鼠标左键切换平行/透视投影，因为距离设置的关系，透视投影下有些部分会不显示，不是bug问题。
#define GLUT_DISABLE_ATEXIT_HACK
#include "GLUT.H"
#include <math.h>
#include <string.h> 
int nearplane_width = 600; //视景体宽度
int nearplane_height = 600; //视景体高度
int nearplane_distance = 50; //视景体近平面与视点距离
int farplane_distance = nearplane_distance + 1000; //视景体远平面与视点距离

int judge = 1;

//齐次坐标下的点和向量
struct my_v_homogeneous
{
	float x;
	float y;
	float z;
	float ratio;
};
struct face
{
	int face[3];
};
struct edge
{
	int start;
	int end;
};
struct B_body
{
	struct my_v_homogeneous port[4];
	struct face face[4];
	struct edge edge[6];
};
// 一整个结构体B_body存储四个点，四个面和六条边
struct B_body Bbody;

//box顶点坐标
//每条边都是直线
struct my_v_homogeneous body[4];
struct my_v_homogeneous eye[1];

//初始化正方形顶点坐标
void init(void)
{
	eye[0].x = -5;
	eye[0].y = -5;
	eye[0].z = -5;
	eye[0].ratio = 1;
	//四个顶点
	body[0].x = -10;
	body[0].y = -10;
	body[0].z = -10;
	body[0].ratio = 1;

	body[1].x = 50;
	body[1].y = -10;
	body[1].z = -10;
	body[1].ratio = 1;

	body[2].x = 60;
	body[2].y = -2;
	body[2].z = -8;
	body[2].ratio = 1;

	body[3].x = 70;
	body[3].y = 60;
	body[3].z = -8;
	body[3].ratio = 1;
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

		glColor3f(0.0, 0.0, 1.0);//蓝色z轴
		glVertex3f(0.0, 0.0, nearplane_height);
		glVertex3f(0.0, 0.0, -nearplane_height);
	glEnd();
}

//绘制内容
void display(void)
{
	glClearColor(1.f, 1.f, 1.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	draw_coordinate(); //绘制坐标系

	glColor3f(157.0 / 256, 195.0 / 256, 230.0 / 256);
	
	//绘制BOX,默认顶点之间通过直线段相连
	glBegin(GL_LINES); //GL_LINE_LOOP
		 //前面4条边
		glVertex3i((floor)(body[0].x + 0.5), (floor)(body[0].y + 0.5), (floor)(body[0].z + 0.5));
		glVertex3i((floor)(body[1].x + 0.5), (floor)(body[1].y + 0.5), (floor)(body[1].z + 0.5));

		glVertex3i((floor)(body[1].x + 0.5), (floor)(body[1].y + 0.5), (floor)(body[1].z + 0.5));
		glVertex3i((floor)(body[2].x + 0.5), (floor)(body[2].y + 0.5), (floor)(body[2].z + 0.5));

		glVertex3i((floor)(body[2].x + 0.5), (floor)(body[2].y + 0.5), (floor)(body[2].z + 0.5));
		glVertex3i((floor)(body[3].x + 0.5), (floor)(body[3].y + 0.5), (floor)(body[3].z + 0.5));

		glVertex3i((floor)(body[3].x + 0.5), (floor)(body[3].y + 0.5), (floor)(body[3].z + 0.5));
		glVertex3i((floor)(body[0].x + 0.5), (floor)(body[0].y + 0.5), (floor)(body[0].z + 0.5));

		glVertex3i((floor)(body[2].x + 0.5), (floor)(body[2].y + 0.5), (floor)(body[2].z + 0.5));
		glVertex3i((floor)(body[0].x + 0.5), (floor)(body[0].y + 0.5), (floor)(body[0].z + 0.5));

		glVertex3i((floor)(body[1].x + 0.5), (floor)(body[1].y + 0.5), (floor)(body[1].z + 0.5));
		glVertex3i((floor)(body[3].x + 0.5), (floor)(body[3].y + 0.5), (floor)(body[3].z + 0.5));
	glEnd(); 
	glutSwapBuffers();
}
//////////////////////////////////////////////齐次平移变换-所需函数//////////////////////////////////////////////
//矩阵向量相乘
struct my_v_homogeneous matrix_multiply_vector(float matrix[][4], struct my_v_homogeneous input_v)
{
	struct my_v_homogeneous translated_v;
	translated_v.x = matrix[0][0] * input_v.x + matrix[0][1] * input_v.y + matrix[0][2] * input_v.z + matrix[0][3] * input_v.ratio;
	translated_v.y = matrix[1][0] * input_v.x + matrix[1][1] * input_v.y + matrix[1][2] * input_v.z + matrix[1][3] * input_v.ratio;
	translated_v.z = matrix[2][0] * input_v.x + matrix[2][1] * input_v.y + matrix[2][2] * input_v.z + matrix[2][3] * input_v.ratio;
	translated_v.ratio = matrix[3][0] * input_v.x + matrix[3][1] * input_v.y + matrix[3][2] * input_v.z + matrix[3][3] * input_v.ratio;
	return translated_v;
}

//齐次平移变换
void my_traslate_homogeneous(struct my_v_homogeneous* polygon, int vertex_count, float tx, float ty,float tz)
{
	//装配生成平移矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	translate_matrix[0][3] = tx;
	translate_matrix[1][3] = ty;
	translate_matrix[2][3] = tz;

	//遍历并平移多边形每个顶点
	for (int vIndex = 0; vIndex < vertex_count; vIndex++)
	{
		struct my_v_homogeneous input_v;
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
void xz_my_traslate_homogeneous(struct my_v_homogeneous* polygon, int vertex_count, float theta, char k)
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
		struct my_v_homogeneous input_v;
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
void eyexz_my_traslate_homogeneous(struct my_v_homogeneous* polygon, int vertex_count, float theta, char k)
{
	//装配生成旋转矩阵 
	float translate_matrix[4][4];
	memset(translate_matrix, 0, sizeof(int) * 16);
	translate_matrix[0][0] = translate_matrix[1][1] = translate_matrix[2][2] = translate_matrix[3][3] = 1;//对角线赋值为1
	if (k == 'a' || k == 'A')//rao x zhuan
	{
		translate_matrix[1][1] = cos(theta);
		translate_matrix[1][2] = -sin(theta);
		translate_matrix[2][1] = sin(theta);
		translate_matrix[2][2] = cos(theta);

	}
	if (k == 's' || k == 'S')//rao y zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[2][0] = -sin(theta);
		translate_matrix[0][2] = sin(theta);
		translate_matrix[2][2] = cos(theta);
	}
	if (k == 'd' || k == 'D')//rao z zhuan
	{
		translate_matrix[0][0] = cos(theta);
		translate_matrix[1][0] = sin(theta);
		translate_matrix[0][1] = -sin(theta);
		translate_matrix[1][1] = cos(theta);
	}
	//遍历并 xuanzhuan 多边形每个顶点
	for (int vIndex = 0; vIndex < vertex_count; vIndex++)
	{
		struct my_v_homogeneous input_v;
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
///////////////////////////////////////////////////////////////////////////////////////////
//键盘交互事件
void keyboard(unsigned char key, int x, int y)
{
	xz_my_traslate_homogeneous(body, 4, 3.14/180*15,key);
	glutPostRedisplay();

	switch (key)
	{
	case 'w':
	case 'W':
	{
		my_traslate_homogeneous(body, 4, 0, -100, 0);
		xz_my_traslate_homogeneous(body, 4, 3.14 / 180 * 45, 'z');
		xz_my_traslate_homogeneous(body, 4, 3.14 / 180 * 30, 'z');
		xz_my_traslate_homogeneous(body, 4, -3.14 / 180 * 45, 'z');
		my_traslate_homogeneous(body, 4, 0, 100, 0);
		glutPostRedisplay();
		break;
	}
	////ASD分别视点绕XYZ轴转
	//case 's':
	//case 'S':
	//{
	//	eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, key);
	//	glutPostRedisplay();
	//	break;
	//}
	//case 'a':
	//case 'A':
	//{
	//	eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, key);
	//	glutPostRedisplay();
	//	break;
	//}
	//case 'd':
	//case 'D':
	//{
	//	eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, key); 
	//	glutPostRedisplay();
	//	break;
	//}
	case 'n':
	case 'N':
	{
		my_traslate_homogeneous(body, 4, 0, 0, 1); //向z轴正方向移动1个单元
		glutPostRedisplay();
		break;
	}
	case 'f':
	case 'F':
	{
		my_traslate_homogeneous(body, 4, 0, 0, -1); //向z轴负方向移动1个单元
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
	glViewport(0, 0, (GLsizei)w, (GLsizei)h);//窗口,实际电脑看到的
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	if (judge == 1) {
		if (w <= h)
			glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
				-nearplane_distance, farplane_distance); //相对于视点
		else
			glOrtho(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height, 0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height,
				-nearplane_distance, farplane_distance);
	}
	else {
		if (w <= h)
			glFrustum(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width, 0.5 * nearplane_height * (GLfloat)nearplane_height / (GLfloat)nearplane_width,
				nearplane_distance, farplane_distance); //相对于视点
		else
			glFrustum(-0.5 * nearplane_width, 0.5 * nearplane_width, -0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height, 0.5 * nearplane_height * (GLfloat)nearplane_width / (GLfloat)nearplane_height,
				nearplane_distance, farplane_distance);

	}
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(0, 0, 50, 0, 0, 0, 0, 1, 0);
}

//鼠标交互事件
void mouse(int button, int state, int x, int y)
{
	switch (button)
	{
	case GLUT_LEFT_BUTTON:
		if (state == GLUT_DOWN)
		{
			judge = -judge;
			//eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, 'a');
			reshape(nearplane_width, nearplane_height);
			glutPostRedisplay();
		}
		break;
	case GLUT_MIDDLE_BUTTON:
		if (state == GLUT_DOWN)
		{
			//eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, 's');
			reshape(nearplane_width, nearplane_height);
			glutPostRedisplay();
		}
		break;
	case GLUT_RIGHT_BUTTON:
		if (state == GLUT_DOWN)
		{
			//eyexz_my_traslate_homogeneous(eye, 1, 3.14 / 180 * 30, 'd');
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
	glutCreateWindow("变换");

	init();

	glutReshapeFunc(reshape);
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutMouseFunc(mouse);
	glutMainLoop();
	return 0;
}


