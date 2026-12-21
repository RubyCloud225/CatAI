#pragma once

#include <algorithm>
#include <array>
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
    double stretch{}, jump{}, headTurn{}, headTilt{}, blink{}, earTwitch{}, yawn{}, sit{};
    bool perch=false;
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
// Simple continuous action curves. The UI supplies elapsed seconds, not frames.
inline double pulse(double t) { return std::sin(pi*std::clamp(t,0.0,1.0)); }
inline Pose wakePose(Pose from,double t) {
    const double rise=ease(t/.65), settle=ease(t/2.2);
    Pose p=idlePose(0);
    p.x=from.x*(1-settle); p.z=from.z*(1-settle);
    p.yaw+=std::remainder(from.yaw-p.yaw,2*pi)*(1-settle);
    p.curl=from.curl*(1-rise);
    p.stretch=pulse((t-.45)/1.65)*from.curl;
    p.yawn=pulse((t-.60)/.85)*from.curl;
    p.blink=pulse((t-.45)/1.2)*from.curl;
    return p;
}
inline Pose buildPose(double t,bool success) {
    Pose p=idlePose(0); p.gait=t*10;
    if(success) {
        p.jump=.34*pulse((t-.25)/.65)+.18*pulse((t-1.0)/.55);
        p.earTwitch=.15*pulse(t/1.75);
        p.headTilt=.16*pulse(t/1.75);
    } else {
        p.earTwitch=-.48*pulse(t/1.8);
        p.headTilt=-.20*pulse(t/1.8);
        p.blink=.55*pulse(t/1.5);
    }
    return p;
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
        const Vec p=rotate(position)+Vec{pose_.x,pose_.jump,pose_.z};
        return {image_.width*0.5+scale_*dot(p,right_),
                image_.height*(pose_.perch?.87:.81)-scale_*dot(p,up_),dot(p,view_),
                0.53+0.43*std::max(0.0,dot(rotate(normal),light_))+
                0.13*std::pow(std::max(0.0,1.0-dot(rotate(normal),view_)),3)};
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
    template<std::size_t N>
    void tube(const std::array<Vec,N>& points,double base,double tip,Color color) {
        static_assert(N>=2);
        constexpr int rings=static_cast<int>((N-1)*7), slices=16;
        const auto sample=[&](double t) {
            const double q=std::clamp(t,0.0,1.0)*(N-1);
            const auto i=std::min(N-2,static_cast<std::size_t>(q));
            const double u=q-i;
            const Vec a=points[i?i-1:0], b=points[i], c=points[i+1], d=points[std::min(N-1,i+2)];
            return (b*2+(c-a)*u+(a*2-b*5+c*4-d)*(u*u)+
                    (b*3-a-c*3+d)*(u*u*u))*.5;
        };
        std::array<Screen,slices> prev{};
        Vec previousAxis{};
        for(int i=0;i<=rings;++i) {
            const double t=double(i)/rings;
            const Vec center=sample(t);
            const Vec tangent=unit(sample(t+.001)-sample(t-.001));
            // Parallel-transport the ring orientation to avoid twisting at
            // near-vertical segments, especially in the moving legs.
            Vec a=i?unit(previousAxis-tangent*dot(previousAxis,tangent)):Vec{};
            if(dot(a,a)<.1)
                a=unit(cross(tangent,std::abs(tangent.y)>.98?Vec{0,0,1}:Vec{0,1,0}));
            previousAxis=a;
            const Vec b=cross(tangent,a);
            // Keep the final cross-section round rather than pointed.
            const double radius=(base*(1-t)+tip*t)*std::sqrt(std::clamp((1-t)*8.,0.,1.));
            std::array<Screen,slices> ring{};
            for(int j=0;j<slices;++j) {
                const double angle=2*pi*j/slices;
                const Vec n=a*std::cos(angle)+b*std::sin(angle);
                ring[j]=project(center+n*radius,unit(n+tangent*(t>.875?(t-.875)*4:0)));
            }
            if(i) for(int j=0;j<slices;++j) {
                const int k=(j+1)%slices;
                triangle(prev[j],ring[j],ring[k],color);
                triangle(prev[j],ring[k],prev[k],color);
            }
            prev=ring;
        }
    }
    Vec headAxis(Vec v) const {
        const double c=std::cos(pose_.headTurn),s=std::sin(pose_.headTurn);
        v={c*v.x+s*v.z,v.y,-s*v.x+c*v.z};
        const double a=std::cos(pose_.headTilt),b=std::sin(pose_.headTilt);
        return {a*v.x-b*v.y,b*v.x+a*v.y,v.z};
    }
    void face(Vec a,Vec b,Vec c,Color color) {
        Vec n=unit(cross(b-a,c-a));
        if(dot(rotate(n),view_)<0) n=n*(-1);
        triangle(project(a,n),project(b,n),project(c,n),color);
    }
    void ear(Vec head,double side,Color fur,Color pink) {
        const auto pt=[&](Vec v){return head+headAxis(v);};
        const Vec a=pt({.13,.21,side*.10});
        const Vec b=pt({.08,.17,side*.36});
        const Vec tip=pt({-.06,.60+.10*pose_.earTwitch,side*(.28-.18*pose_.earTwitch)});
        const Vec back=pt({-.18,.19,side*.24});
        face(a,b,tip,fur); face(b,back,tip,fur);
        face(back,a,tip,fur); face(a,back,b,fur);
        const Vec center=(a+b+tip)*(1.0/3);
        const auto inner=[&](Vec v){return mix(center,v,.68)+headAxis({.013,0,0});};
        face(inner(a),inner(b),inner(tip),pink);
    }
public:
    Renderer(int w,int h,Pose pose)
      : image_{w,h,std::vector<std::uint32_t>(std::size_t(w)*h)},
        depth_(std::size_t(w)*h,-1e9),pose_(pose),
        scale_(std::min(h/2.38,w/5.0)) {}

    Image draw() {
        const Color fur{147,151,192}, muzzle{177,178,209}, pink{148,112,149},
                    dark{34,31,54}, iris{156,205,119}, paw{151,154,194}, glint{248,248,255};
        const double c=pose_.curl, k=pose_.stride, st=pose_.stretch, sit=pose_.sit*(1-c);
        const double bob=.025*k*std::sin(2*pose_.gait);
        const double breath=.014*(1-c)*std::sin(pose_.gait*.35);
        const Vec body=mix(mix({-.19-.08*st,.77+bob-.12*st,0},{-.25,.66,0},sit),{-.24,.38,0},c);
        const Vec head=mix(mix({.48+.32*st,1.12+bob-.42*st,0},{.18,1.35,0},sit),{.36,.40,.26},c);
        // A long rounded torso and integrated neck.
        ellipsoid(body,{.83+.13*st-.16*c-.15*sit,.36+breath,.34+.09*c},fur,{1,1.6*sit,0},20,30);
        // Neck blends well inside the torso and head rather than forming a collar.
        ellipsoid(mix(mix({.35+.12*st,.93-.24*st+bob,0},{.09,1.06,0},sit),{.12,.37,.08},c),
                  {.32,.29-.06*c,.26},fur,{.5,1,0},14,22);
        for(int front=0;front<2;++front) for(int side=-1;side<=1;side+=2) {
            const double x=front?.34:-.58;
            const double phase=pose_.gait+((front==(side>0))?0:pi);
            const Vec hip=mix(mix({x,.68+bob-(front?.22*st:0),side*.21},{front?.26:-.44,front?.78:.38,side*.24},sit),{x*.72,.27,side*.25},c);
            const Vec foot=mix(mix({x+.21*k*std::sin(phase)+(front?.46*st:0),
                .085+.11*k*std::max(0.0,std::cos(phase))+.07*pose_.jump,side*.23},{front?.52:-.33,.09,side*.25},sit),
                {x*.43+.15,.09,side*.27},c);
            const Vec knee=mix(hip,foot,.51)+Vec{front?-.04:.12,0,0};
            tube(std::array<Vec,4>{hip,knee,foot,foot+Vec{.08,0,0}},front?.125:.15,.085,fur);
            ellipsoid(foot+Vec{.035,0,0},{.17,.085,.112},paw,{1,0,0},10,18);
        }
        // A single smooth swept tail mesh, relaxed behind the cat and wrapped
        // along the floor when curled. No separate links or visible joints.
        const std::array<Vec,7> standing{{{-.76,.77,0},{-1.01,.65,-.02},{-1.27,.43,.02},
            {-1.50,.23,.08},{-1.65,.19,.24},{-1.64,.24,.43},{-1.55,.29,.55}}};
        const std::array<Vec,7> sleeping{{{-.69,.39,0},{-.80,.29,.27},{-.66,.18,.56},
            {-.36,.14,.67},{-.02,.13,.72},{.33,.13,.66},{.61,.14,.44}}};
        std::array<Vec,7> tail{};
        for(std::size_t i=0;i<tail.size();++i) {
            tail[i]=mix(mix(standing[i],sleeping[i],sit*.75),sleeping[i],c);
            tail[i].z+=.16*(1-c)*double(i)/6*std::sin(pose_.gait*.55+i*.4);
            tail[i].y+=.10*pose_.jump*double(i)/6;
        }
        tube(tail,.136,.065,fur);
        // Head, movable ears and facial features share an articulated transform.
        const auto hp=[&](Vec v){return head+headAxis(v);};
        ellipsoid(head,{.39,.37,.36},fur,headAxis({1,0,0}),17,26);
        ear(head,-1,fur,pink); ear(head,1,fur,pink);
        const double open=std::clamp(1-c-pose_.blink,0.0,1.0);
        for(int side=-1;side<=1;side+=2) {
            ellipsoid(hp({.29,-.115,side*.115}),{.136,.118,.145},muzzle,headAxis({1,0,0}));
            const Vec normal=unit({.84,.1,side*.54});
            const Vec e{.288,.075,side*.220};
            ellipsoid(hp(e),{.035,.101*open+.010,.092},dark,headAxis(normal),12,20);
            if(open>.15) {
                ellipsoid(hp(e+normal*.026),{.017,.081*open,.081},iris,headAxis(normal),12,18);
                ellipsoid(hp(e+normal*.039),{.009,.072*open,.049},dark,headAxis(normal),10,16);
                ellipsoid(hp(e+normal*.047+Vec{0,.030,side*.014}),{.014,.018,.015},glint,headAxis(normal),6,10);
            }
            for(int i=0;i<3;++i) {
                const Vec a=hp({.30,-.13-.025*i,side*.17});
                const Vec b=hp({.29-.045*i,-.07-.06*i,side*(.39+.035*i)});
                link(a,b,.005,muzzle);
            }
        }
        ellipsoid(hp({.418,-.055,0}),{.036,.041,.060},pink,headAxis({1,0,0}));
        if(pose_.yawn>.05)
            ellipsoid(hp({.374,-.20,0}),{.035,.09*pose_.yawn,.075},dark,headAxis({1,0,0}));
        return std::move(image_);
    }
};

inline Image render(int width,int height,Pose pose) {
    return Renderer(std::max(1,width),std::max(1,height),pose).draw();
}

} // namespace catai::desktop::cat3d
