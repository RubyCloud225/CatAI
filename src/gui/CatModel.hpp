#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <utility>

namespace catai::desktop::cat3d {

// Original procedural mesh and orthographic software rasterizer. Coordinates
// are metres in a miniature scene: X forward, Y up, Z across the cat.
struct Vec {
    double x{}, y{}, z{};
    Vec operator+(Vec b) const { return {x+b.x,y+b.y,z+b.z}; }
    Vec operator-(Vec b) const { return {x-b.x,y-b.y,z-b.z}; }
    Vec operator*(double s) const { return {x*s,y*s,z*s}; }
};
inline double dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec cross(Vec a, Vec b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline Vec unit(Vec v) { const double n=std::sqrt(dot(v,v)); return n>1e-9?v*(1/n):Vec{}; }
inline Vec mix(Vec a, Vec b, double t) { return a*(1-t)+b*t; }
inline double ease(double t) { t=std::clamp(t,0.0,1.0); return t*t*(3-2*t); }
inline constexpr double pi=3.14159265358979323846;
struct Pose {
    double x{}, z{}, yaw{-0.65}, gait{}, stride{}, curl{};
};
inline constexpr double sleepTime=25.0;

// A closed stroll inside the habitat followed by a smooth settling pose.
// The pose is deterministic: no dependency on timer frequency or wall time.
inline Pose idlePose(double seconds) {
    const double travel=std::clamp((seconds-3.0)/16.0,0.0,1.0);
    const double a=2*pi*ease(travel);
    const double stride=ease((seconds-3)/1.3)*ease((19-seconds)/1.3);
    return {1.05*std::sin(a), 0.28*(std::cos(a)-1),
            a+std::atan2((.28-1.05)*std::sin(a)*std::cos(a),
                         1.05*std::cos(a)*std::cos(a)+.28*std::sin(a)*std::sin(a))
                 -.65*(1-stride), seconds*8.7, stride, ease((seconds-20)/5)};
}
struct Image {
    int width{}, height{};
    std::vector<std::uint32_t> pixels;
};
struct Color { double r,g,b; };
struct Screen { double x,y,z,light; };

class Renderer {
    Image image_;
    std::vector<double> depth_;
    Pose pose_;
    double scale_;
    const Vec view_=unit({3.2,2.55,5.0});
    const Vec right_=unit(cross({0,1,0},view_));
    const Vec up_=cross(view_,right_);
    const Vec light_=unit({1,3,2});

    Vec rotate(Vec v) const {
        const double c=std::cos(pose_.yaw),s=std::sin(pose_.yaw);
        return {c*v.x+s*v.z,v.y,-s*v.x+c*v.z};
    }
    Screen project(Vec position, Vec normal) const {
        const Vec p=rotate(position)+Vec{pose_.x,0,pose_.z};
        return {image_.width*0.5+scale_*dot(p,right_),
                image_.height*0.81-scale_*dot(p,up_),dot(p,view_),
                0.47+0.53*std::max(0.0,dot(rotate(normal),light_))};
    }
    static double edge(Screen a, Screen b,double x,double y) {
        return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
    }
    void triangle(Screen a,Screen b,Screen c,Color color) {
        const double area=edge(a,b,c.x,c.y);
        if(std::abs(area)<1e-8) return;
        const int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
        const int x1=std::min(image_.width-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
        const int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
        const int y1=std::min(image_.height-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
        for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            const double u=edge(b,c,x+.5,y+.5)/area;
            const double v=edge(c,a,x+.5,y+.5)/area;
            const double w=1-u-v;
            if(u<0||v<0||w<0) continue;
            const double z=u*a.z+v*b.z+w*c.z;
            const auto i=std::size_t(y)*image_.width+x;
            if(z<=depth_[i]) continue;
            depth_[i]=z;
            const double shade=u*a.light+v*b.light+w*c.light;
            const auto channel=[&](double value) {
                return std::uint32_t(std::clamp(value*shade,0.0,255.0));
            };
            image_.pixels[i]=0xff000000u|(channel(color.r)<<16)|(channel(color.g)<<8)|channel(color.b);
        }
    }
    void ellipsoid(Vec center,Vec radii,Color color,
                   Vec axis={1,0,0}, int rings=10,int slices=16) {
        const Vec ex=unit(axis);
        const Vec ey=unit(cross(std::abs(ex.y)>.95?Vec{0,0,1}:Vec{0,1,0},ex));
        const Vec ez=cross(ex,ey);
        // Local transverse axes default to world Y/Z (with signs immaterial).
        const auto vertex=[&](int r,int s) {
            const double phi=pi*r/rings,theta=2*pi*s/slices;
            const Vec n{std::cos(phi),std::sin(phi)*std::cos(theta),std::sin(phi)*std::sin(theta)};
            const Vec p=center+ex*(n.x*radii.x)+ez*(n.y*radii.y)+ey*(n.z*radii.z);
            return project(p,unit(ex*(n.x/radii.x)+ez*(n.y/radii.y)+ey*(n.z/radii.z)));
        };
        for(int r=0;r<rings;++r) for(int s=0;s<slices;++s) {
            const auto a=vertex(r,s), b=vertex(r+1,s), c=vertex(r+1,s+1), d=vertex(r,s+1);
            triangle(a,b,c,color); triangle(a,c,d,color);
        }
    }
    void link(Vec a,Vec b,double radius,Color color) {
        ellipsoid((a+b)*.5,{std::sqrt(dot(b-a,b-a))*.5+radius*.65,radius,radius},color,b-a,7,12);
    }
    void face(Vec a,Vec b,Vec c,Color color) {
        Vec n=unit(cross(b-a,c-a));
        if(dot(rotate(n),view_)<0) n=n*(-1);
        triangle(project(a,n),project(b,n),project(c,n),color);
    }
    void ear(Vec head,double side,Color fur,Color pink) {
        const Vec a=head+Vec{.15,.25,side*.13};
        const Vec b=head+Vec{.11,.22,side*.42};
        const Vec tip=head+Vec{-.015,.68,side*.37};
        const Vec back=head+Vec{-.19,.24,side*.29};
        face(a,b,tip,fur); face(b,back,tip,fur);
        face(back,a,tip,fur); face(a,back,b,fur);
        const Vec center=(a+b+tip)*(1.0/3);
        const auto inner=[&](Vec v){return mix(center,v,.68)+Vec{.013,0,0};};
        face(inner(a),inner(b),inner(tip),pink);
    }
public:
    Renderer(int w,int h,Pose pose)
      : image_{w,h,std::vector<std::uint32_t>(std::size_t(w)*h)},
        depth_(std::size_t(w)*h,-1e9),pose_(pose),
        scale_(std::min(h/2.38,w/5.0)) {}

    Image draw() {
        const Color fur{229,166,117}, cream{255,222,181}, pink{234,147,158},
                    dark{65,42,63}, paw{245,196,151}, stripe{198,131,91};
        const double c=pose_.curl, k=pose_.stride;
        const double bob=.035*k*std::sin(2*pose_.gait);
        const Vec body=mix({-.19,.68+bob,0},{-.22,.42,0},c);
        const Vec head=mix({.43,1.04+bob,0},{.39,.48,.21},c);
        ellipsoid(body,{.73-.10*c,.42,.39+.07*c},fur);
        // Four articulated legs. Opposite diagonal pairs share a walk cycle.
        for(int front=0;front<2;++front) for(int side=-1;side<=1;side+=2) {
            const double x=front?.30:-.56;
            const double phase=pose_.gait+((front==(side>0))?0:pi);
            const Vec hip=mix({x,.60+bob,side*.27},{x*.74,.30,side*.25},c);
            const Vec foot=mix({x+.22*k*std::sin(phase),.12+.14*k*std::max(0.0,std::cos(phase)),side*.29},
                               {x*.45+.15,.12,side*.27},c);
            const Vec knee=mix(hip,foot,.54)+Vec{front?-.035:.08,0,0};
            link(hip,knee,.145,fur); link(knee,foot,.105,fur);
            ellipsoid(foot,{.18,.115,.13},paw);
        }
        // Tapered articulated tail, rounding the front of the sleeping cat.
        const Vec standing[]={{-.77,.72,0},{-1.03,.85,0},{-1.19,1.11,.02},
                              {-1.14,1.39,.05},{-.96,1.52,.13},{-.78,1.48,.2}};
        const Vec sleeping[]={{-.71,.42,0},{-.77,.30,.33},{-.49,.20,.57},
                              {-.09,.18,.65},{.34,.18,.59},{.54,.21,.42}};
        for(int i=0;i<5;++i) {
            Vec a=mix(standing[i],sleeping[i],c),b=mix(standing[i+1],sleeping[i+1],c);
            a.z+=.10*(1-c)*std::sin(pose_.gait*.55+i*.55);
            b.z+=.10*(1-c)*std::sin(pose_.gait*.55+(i+1)*.55);
            link(a,b,.112-.009*i,i==4?stripe:fur);
        }
        ellipsoid(head,{.48,.44,.45},fur);
        ear(head,-1,fur,pink); ear(head,1,fur,pink);
        // Cheeks and nose are geometry rather than screen-space stickers.
        for(int side=-1;side<=1;side+=2) {
            ellipsoid(head+Vec{.36,-.14,side*.15},{.18,.17,.20},cream);
            const Vec eye=head+Vec{.345,.095,side*.27};
            ellipsoid(eye,{.055,.096*(1-c)+.012,.058},dark);
            if(c<.8) ellipsoid(eye+Vec{.036,.034,.018*side},{.025,.024,.022},{255,245,222}, {1,0,0},6,10);
        }
        ellipsoid(head+Vec{.505,-.08,0},{.053,.055,.082},pink);
        return std::move(image_);
    }
};

inline Image render(int width,int height,Pose pose) {
    return Renderer(std::max(1,width),std::max(1,height),pose).draw();
}

} // namespace catai::desktop::cat3d
