#pragma once
#include <iostream>
#include <cmath>
using namespace std;
#include <algorithm>  // std::max

class lightvec {
public:
    // 构造函数
    lightvec (){}
    lightvec(float x, float y, float z) : x(x), y(y), z(z) {}

    // 向量加法
    lightvec operator+(const lightvec& other) const {
        return lightvec(x + other.x, y + other.y, z + other.z);
    }

    // 向量减法
    lightvec operator-(const lightvec& other) const {
        return lightvec(x - other.x, y - other.y, z - other.z);
    }

    // 向量与标量乘法
    lightvec operator*(float scalar) const {
        return lightvec(x * scalar, y * scalar, z * scalar);
    }
    // 向量与标量chufa
    lightvec operator/(float scalar) const {
        return lightvec(x / scalar, y / scalar, z / scalar);
    }
    // 向量点积
    float dot(const lightvec& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    // 点乘（返回类型为 lightvec, 用于类似 .dotcross 操作）
    lightvec vecdot(const lightvec& other) const {
        return lightvec(x * other.x, y * other.y, z * other.z);
    }
    lightvec normalize() const {
        float len = std::sqrt(x * x + y * y + z * z);
        return lightvec(x / len, y / len, z / len);
        
       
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
class phonglighting {
public:

    //构造函数
    phonglighting(const lightvec& ambient, const lightvec& light, const lightvec& tex, float shininess)
        : ambientcolor(ambient), lightcolor(light),texcolor(tex), shininess(shininess) {}

    // 计算环境光
    lightvec calculateambient() const {
        float ka = 0.3;
       // return ambientcolor * ka;
        return ambientcolor*ka;//环境光 乘 材质再乘环境光反射系数？
    }

    // 计算漫反射光
    lightvec calculatediffuse(const lightvec& lightdir, const lightvec& normal) const {//漫反射率？？
        float kd = 0.6;//漫反射系数
        float dotproduct = std::max(0.0f, lightdir.dot(normal)); //入射光方向定义为物体表面指向光源，normal物体表面法向量 //即当法向量与入射光之间的夹角超过超过九十度则不予考虑
        //归一化normalize

        //printf("lightdir %lf %lf %lf \n", lightdir.x, lightdir.y, lightdir.z);
        //printf("dot diffuse%f\n", dotproduct);
        return (lightcolor * dotproduct)*kd;
       // return (lightcolor * dotproduct) * kd;
    }

    // 计算镜面反射光
    lightvec calculatespecular(const lightvec& lightdir, const lightvec& viewdir, const lightvec& normal) const {
        float ks = 0.8;//反射系数
        //光线方向与视角方向点成，出来个浮点数，再和视角方向的xyz分别乘，镜面反射公式，
        //lightvec temp = normal * (2 * lightdir.dot(normal));  // 反射向量计算
        //lightvec reflection = (temp-lightdir).normalize() ;
        //float dotproduct = std::max(0.0f, reflection.dot(viewdir));//viewidr向量指向视点
         
        //半角向量，blinn phong
        lightvec half_light = (lightdir + viewdir).normalize();
        float dotproduct = max(0.0f, half_light.dot(normal));
        //return lightcolor * std::pow(dotproduct, shininess) * ks;
        return lightcolor * std::pow(dotproduct, shininess)*ks;  //向量和标量相乘
    }
    // 计算最终的光照结果
    lightvec result_light(const lightvec& lightdir, const lightvec& normal, const lightvec& viewdir) const {
        lightvec ambient = calculateambient();  // 计算环境光
        lightvec diffuse = calculatediffuse(lightdir, normal);  // 计算漫反射光
        lightvec specular = calculatespecular(lightdir, viewdir, normal);  // 计算镜面反射光

       // 合并光照结果
     
      //return ambient + diffuse + specular;
       return (ambient + diffuse + specular).vecdot(texcolor);
      
    }
private:
    lightvec ambientcolor;//环境光颜色
    lightvec lightcolor;//点光源颜色
    lightvec texcolor;//材质颜色
    float shininess;//高光系数，控制高光锐利度
};
//用法
//lightvec ambient(0.2f, 0.2f, 0.2f);  // 环境光颜色（RGB）
//lightvec light(1.0f, 1.0f, 1.0f);    // 点光源颜色（RGB）
//lightvec tex(1.0f, 1.0f, 1.0f);     // 材质颜色（RGB）
//float shininess = 32.0f;             // 高光系数
//
//phonglighting phong(ambient, light, tex, shininess);
//
//// 光源方向（从物体表面到光源的方向）
//lightvec lightdir(1.0f, -1.0f, 0.0f);
//lightvec normal(0.0f, 0.0f, 1.0f);  // 假设法线指向Z轴
//lightvec viewdir(0.0f, 0.0f, 1.0f); // 观察者的方向（从物体表面向外指向）
//
//lightvec result = phong.result_light(lightdir, normal, viewdir);
