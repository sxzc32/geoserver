#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<unistd.h>
#include<time.h>
#include<sys/time.h>
#include<netdb.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<netdb.h>
#include<limits.h>
#include<stdint.h>
#include<pthread.h>
#include<iconv.h>
#include<errno.h>
#include<zlib.h>
#include<geos_c.h>
#include</usr/include/math.h>
#include "sds.h"
#include "hiredis.h"
#include</usr/local/postgresql/include/sqlca.h>
#include</usr/local/postgresql/include/libpq-fe.h>
#include<proj.h>
#include<geodesic.h>
#ifdef __has_include
#if __has_include(<SFCGAL/capi/sfcgal_c.h>)
#include<SFCGAL/capi/sfcgal_c.h>
#elif __has_include("/usr/local/sfcgal/include/SFCGAL/capi/sfcgal_c.h")
#include</usr/local/sfcgal/include/SFCGAL/capi/sfcgal_c.h>
#endif
#endif
#include<gdal/gdal.h>
#include<gdal/gdal_alg.h>
#include<gdal/cpl_conv.h>
#ifdef __has_include
#if __has_include(<gdal/gdal_frmts.h>)
#include<gdal/gdal_frmts.h>
#elif __has_include("/usr/local/gdal/include/gdal_frmts.h")
#include</usr/local/gdal/include/gdal_frmts.h>
#endif
#endif
#include<gdal/ogr_srs_api.h>    //解决OGRSpatialReferenceH类型的问题
#ifdef __has_include
#if __has_include("/usr/local/eccodes/include/eccodes.h")
#include</usr/local/eccodes/include/eccodes.h>
#include</usr/local/eccodes/include/grib_api.h>
#endif
#endif
#ifdef __has_include
#if __has_include("/usr/local/freeimage/include/FreeImage.h")
#include</usr/local/freeimage/include/FreeImage.h>
#endif
#endif
#include<png.h>
#include<mqueue.h>
#include<fcntl.h>
/* 基础类型原依赖 zcsddl basics.h，库拆分后在此自定义（与 basics.h 同型兼容） */
#ifndef PUB_BASIC_TYPES_H
#define PUB_BASIC_TYPES_H
typedef unsigned char t_Bool;
typedef unsigned char t_Byte;
typedef void* t_Pntr;
typedef double t_Real;
typedef signed short int t_Si16;
typedef signed int t_Si32;
typedef unsigned short int t_Ui16;
typedef unsigned int t_Ui32;
typedef unsigned int t_Uint;
typedef unsigned long t_Ui64;
#endif
/* asterix/adsb 解析类型（原 zcsddl common.h/basics.h，库拆分后自带） */
#include "adsb_types.h"
//#include</usr/include/hdf/df.h>
//#include</usr/include/hdf/mfhdf.h>
#include<hdf5/serial/hdf5_hl.h>
#include</usr/include/libxml2/libxml/parser.h>
#include</usr/include/libxml2/libxml/xpath.h>
#include</usr/include/libxml2/libxml/tree.h>
#include "json/json.h"
#include "paho/MQTTClient.h"
#ifdef __has_include
#if __has_include(<pcap.h>)
#include<pcap.h>
#endif
#endif
#ifdef __has_include
#if __has_include(<pcap/dlt.h>)
#include<pcap/dlt.h>
#endif
#endif
//#include </usr/include/sys/capability.h>
#include</usr/include/cjson/cJSON.h>
#include<mosquitto.h>
#include <sys/random.h>
#include "zlog.h"
#include <dlfcn.h>
#include "kdtree.h"
#define MAX_BUFF_LEN 1024*1024*10
#define M_BUFF_LEN 1024*1024*1
#define STD_BUFF_LEN 1024*4
#define EK_BUFF_LEN  1024*8
#define HK_BUFF_LEN  1024*16
#define MK_BUFF_LEN 1024*32
#define SK_BUFF_LEN 1024*64
#define BUFF_LEN 1024
#define LEN 256
#define RDB0 0      //string
#define RDB1 1			//string + expiry
#define RDB2 2			//list
#define RDB3 3			//set
#define RDB4 4			//hash
#define RDB5 5			//sort_set
#define RDB6 6
#define RDB7 7
#define RDB8 8
#define RDB9 9
#define RDB10 10
#define RDB11 11
#define RDB12 12
#define RDB13 13
#define RDB14 14
#define RDB15 15
#ifndef DBCOMCFG
#define DBCOMCFG "cfg/dbcomm.ini"
#endif
#define TIMEOUT 10
#define TRANIDKEY "TRANIDKEY"         //modify by 2021127 add (seq(20))共20位长
#define Assert(condition)   ((void)true)
#define EARTHRADIUS 6371.393
#define PI 3.14159265358979323846
#define MAXPTHREADNUM 30
#define POSIXMQMSGMAXLEN EK_BUFF_LEN
#define POXISMQNUM 10
#define EARTHRSEMIADIUS 6378137   //长半轴，代表赤道的半径
#define FLATTENING 1/298.257223563  //扁率
#define RID_FSPEC_LENGTH 3
// 定义ADS-B解码报文结构
typedef struct {
    uint8_t df;       // 数据格式
    uint8_t ca;       // 能力字段
    uint32_t icao;    // ICAO地址
    uint8_t typeCode; // 类型代码
    double latitude;  // 纬度
    double longitude; // 经度
    uint16_t altitude; // 高度
} DecADSBMessage;

// 定义ADS-B编码报文结构
typedef struct {
    uint8_t df;       // 数据格式
    uint8_t ca;       // 能力字段
    uint32_t icao;    // ICAO地址
    uint8_t typeCode; // 类型代码
    uint32_t latitude; // 纬度
    uint32_t longitude; // 经度
    uint16_t altitude; // 高度
} EncADSBMessage;

//modify by 20250821 add for DF17报文
// 定义DF17解码报文结构
typedef struct {
	bool base_present;	  //0:Invalid 1:Valid (DF=17)
	bool ai_present;	  //0:Invalid 1:Valid (Aircraft identification)(1-4)
	bool ap_present;	  //0:Invalid 1:Valid (Airborne position)(9-18,20-22)
	bool sp_present;	  //0:Invalid 1:Valid (Surface position)(5-8)
	bool av_present;	  //0:Invalid 1:Valid (Airborne velocity)(19)
	bool as_present;	  //0:Invalid 1:Valid (Aircraft status)(28)
	bool ts_present;	  //0:Invalid 1:Valid (Target state and status information)(29)
	bool aos_present;	  //0:Invalid 1:Valid (Aircraft operation status)(31)
	uint8_t df;       // Downlink Format DF=17 
    uint8_t ca;       // Transponder capability 
    int32_t icao;    // ICAO aircraft address 
    uint8_t tc;       // Type code 
    char cs[8+1];      //call sign (Aircraft identification)
    uint8_t wtc;       //Wake vortex category (Aircraft identification)
    uint8_t	air_ss;       //Surveillance status (Airborne position)
    uint8_t air_saf;      //Single antenna flag (Airborne position)
    uint8_t air_q;        //barometric altitude (TC between 9 and 18)'s Q bit (Airborne position)
    double air_alt;       //altitude unit:meters (Airborne position)
    uint8_t air_tim;      //Time (Airborne position)
    bool cpr;         		//CPR Format (Airborne position + Surface position)
    int32_t latitude;  	//Encoded latitude (Airborne position + Surface position)
    int32_t longitude; 	//Encoded longitude (Airborne position)
	uint8_t surf_mov;       //Movement (Surface position)
    bool  surf_s;           //Status for ground track (Surface position)
    uint8_t  surf_trk;      //Ground track unit:degrees (Surface position)
    bool surf_t;            //Time (Surface position)
    uint8_t av_st;          //Sub-type (Airborne velocity) 
    uint8_t av_ic;          //Intent change flag  (Airborne velocity) 
    uint8_t av_ifr;        //IFR capability flag  (Airborne velocity)
    uint8_t av_nucv;       //Navigation uncertainty category for velocity   (Airborne velocity)
    bool   av_vrs;        //Source bit for vertical rate (Airborne velocity)
    bool   av_svr;        //Sign bit for vertical rate (Airborne velocity)
    double av_vr;        //Vertical rate (Airborne velocity) unit:meters/min
    bool  av_sdif;        //Sign bit for GNSS and Baro altitudes difference (Airborne velocity)
    double av_dalt;      //Difference between GNSS and Baro altitudes unit:meters (Airborne velocity)
    bool av_dew;          //Direction for E-W velocity component Sub-type=1,2(ground speed) (Airborne velocity)
    double av_vew;       //East-West velocity component  Sub-type=1,2(ground speed) unit:meters/second (Airborne velocity)
    bool av_dns;			//Direction for N-S velocity component Sub-type=1,2(ground speed) (Airborne velocity)
    double av_vns;        //North-South velocity component Sub-type=1,2(ground speed) unit:meters/second (Airborne velocity)
    bool av_sh;         //Status bit for magnetic heading Sub-type=3,4(air speed) (Airborne velocity)
    double av_hdg;		//Magnetic heading Sub-type=3,4(air speed) unit:degree (Airborne velocity)
    bool av_t;			//Airspeed type Sub-type=3,4(air speed) (Airborne velocity)
    double av_as;		//Airspeed Sub-type=3,4(air speed) unit:meters/second  (Airborne velocity)
    uint8_t aos_st;     //Sub-type code  (Aircraft operation status)
    uint8_t aos0_cc4;     //Enroute operational capabilities (version 0) (Aircraft operation status)
    uint8_t aos0_cc3;     //Terminal area operational capabilities (version 0) (Aircraft operation status)
    uint8_t aos0_cc2;     //Approach/landing operational capabilities (version 0) (Aircraft operation status)
    uint8_t aos0_cc1;     //Surface operational capabilities (version 0) (Aircraft operation status)
    uint8_t aos0_om4;     //Enroute operational status (version 0) (Aircraft operation status)
    uint8_t aos0_om3;     //Terminal area operational status (version 0) (Aircraft operation status)
    uint8_t aos0_om2;     //Approach/landing operational status (version 0) (Aircraft operation status)
    uint8_t aos0_om1;     //Surface operational status (version 0) (Aircraft operation status)
    uint16_t aos1_cc;     //Capacity class codes (version 1) (Aircraft operation status)
    uint16_t aos1_om;     //Operational mode codes (version 1) (Aircraft operation status)
    uint8_t aos1_ver;     //ADS-B version number capabilities (version 1) (Aircraft operation status)
    uint8_t aos1_nic;     //NIC supplement (version 1) (Aircraft operation status)
    uint8_t aos1_nac;     //Navigational accuracy category - position (version 1) (Aircraft operation status)
    uint8_t aos1_baq;     //Barometric altitude quality (version 1) (Aircraft operation status)
    uint8_t aos1_sil;     //Surveillance integrity level (version 1) (Aircraft operation status)
    bool aos1_stp;     //Barometric altitude integrity (version 1) (Aircraft operation status)
    uint8_t aos1_hrd;     //Horizontal reference direction (version 1) (Aircraft operation status)
    uint8_t aos2_cc;     //Capacity class codes (version 2) (Aircraft operation status)
    uint8_t aos2_om;     //Operational mode codes (version 2) (Aircraft operation status)
    uint8_t aos2_ver;     //ADS-B version number (version 2) (Aircraft operation status)
    uint8_t aos2_nic;     //NIC supplement - A (version 2) (Aircraft operation status)
    uint8_t aos2_nac;     //Navigational accuracy category - position (version 2) (Aircraft operation status)
    uint8_t aos2_gva;     //Geometric vertical accuracy (version 2) (Aircraft operation status)
    uint8_t aos2_sil;     //Source integrity level (version 2) (Aircraft operation status)
    bool aos2_stp;     //Barometric altitude integrity (version 2) (Aircraft operation status)
    uint8_t aos2_hrd;     //Horizontal reference direction (version 2) (Aircraft operation status)
    uint8_t aos2_sils;     //SIL supplement (version 2) (Aircraft operation status)
} t_Adsb_msg;

/* Structure used to describe an aircraft in iteractive mode. */
typedef struct {
	uint32_t member;  /* Member ID */
    uint32_t int_icao;      /* ICAO address */
    char icao[7];    /* Printable ICAO address */
    char flight[7];     /* Flight number */
	char callsign[9];   /* Call Sign */
    double altitude;       /* Altitude */
    double speed;          /* Velocity computed from EW and NS components. */
    double track;          /* Angle of flight. */
    double seen;        /* Time at which the last packet was received. */
    long messages;      /* Number of Mode S messages received. */
	uint8_t air_q;      /* DF17 TC=9-18 Q. */
	/* Encoded latitude and longitude as extracted by odd and even
     * CPR encoded messages. */
    uint32_t odd_cprlat;
    uint32_t odd_cprlon;
    uint32_t even_cprlat;
    uint32_t even_cprlon;
    double lat, lon;    /* Coordinated obtained from CPR encoded data. */
    int odd_cprtime, even_cprtime;
    struct aircraft *prev; /* prev aircraft in our linked list. */
    struct aircraft *next; /* Next aircraft in our linked list. */
} t_AirCraft;

/* The hash table used to describe the structure of an aircraft in interactive mode. */
typedef struct {
    uint32_t cap;      /* 桶容量，取 2^n 更快 */
    t_AirCraft **slot;     /* 桶数组 */
} t_AirCraft_hash;

//for tj RD2 System info(D-type)
typedef struct {
	char ver[5];//device version
	char id[10];//device id
	int type;//device type
	long stmp; //timestamp(second)
	int status; //work status(0,1,2,4,8,16,32,64)
	double lon; //device's lon
	double lat; //device's lat
	double alt; //device's alt
	int gps_stat; //gps's status(0,1)
	int sat_num;  //satellite's num(00-12)
	int ant_stat;  //antenna's status(0,1,2,3)
} tj_Dev_info;

//for fj RD2 UAV info(T-type)
typedef struct {
	char ver[5];//device version
	char name[20];//UAV's name
	char uuid[40];//UAV's uuid
	double uav_lon; //UAV's lon
	double uav_lat; //UAV's lat
	double uav_alt; //UAV's alt
	double uav_angle; //UAV's angle
	double uav_dist; //UAV's distance
	double plt_lon; //pilot's lon
	double plt_lat; //pilot's lat
	double plt_angle; //pilot's angle
	double plt_dist; //pilot's distance
	double home_lon; //UAV home's lon
	double home_lat; //UAV home's lat
	long freq; //UAV's frequency(Hz)
} tj_Target_info;

//for EXD Target info
typedef struct{
	char icao[7];   //ICAO
	char callsign[9]; //呼号
	double lat;   //纬度
	double lon;    //经度
	double alt;     //高度
	double speed;   //航速
	double dir;      //航向
	double rate;     //爬升率
	char resp_id[10]; //应答器编号
	char chknum[4];  //校验码
} exd_Target_info;

typedef struct{ 
	double x;
	double y;
	double z; 
} Point3D;

typedef struct{ 
	double x;
	double y;
} Point2D;

typedef struct{
	redisContext *ctx;	 //redis连接句柄
	int flag;            // 使用/空闲标志 0:空闲 1:使用
} redis_pool;

/* Remote ID: */
typedef struct
{
    t_Bool present;
    /* Remote ID present */
    char value[20+1];     
    /* Remote ID */
} t_Remote_ID;

/* Real Name Mark: */
typedef struct
{
    t_Bool present;
    /* Real Name Mark present */
    char value[8+1];     
    /* Real Name Mark */
} t_Real_Name_Mark;

/* Uav Oper Category: */
typedef struct
{
    t_Bool present;
    /* Uav Oper Category present */
    t_Byte value;     
    /* Uav Oper Category */
} t_Uav_Oper_Category;

/* Uav Category: */
typedef struct
{
    t_Bool present;
    /* Uav Category present */
    t_Byte value;     
    /* Uav Category */
} t_Uav_Category;

/* RPS Location type: */
typedef struct
{
    t_Bool present;
    /* RPS Location type present */
    t_Byte value;     
    /* RPS Location type */
} t_Rps_Location_Type;


/* Coording Position: */
typedef struct
{
    t_Bool present;
    /* Coord position present */
    t_Real value_latitude;
    /* Coord latitude; degree */
    t_Real value_longitude;
    /* Coord longitude; degree */
} t_Coord_Position;

/* Geom Altitude: */
typedef struct
{
    t_Bool present;
    /* Geom altitude present */
    t_Real value;
    /* Geom altitude; metres */
} t_Geom_Altitude;

/* Track Angle: */
typedef struct
{
    t_Bool present;
    /* Track angle present */
    t_Real value;
    /* Track angle; degree */
} t_Track_Angle;

/* Ground speed: */
typedef struct
{
    t_Bool present;
    /* Indicated groundspeed present */
    t_Real value;
    /* Ground speed; metres/second */
} t_Ground_speed;

/* Relative height: */
typedef struct
{
    t_Bool present;
    /* Relative height present */
    t_Real value;
    /* Relative height; metres */
} t_Relative_Height;

/* Vertical speed: */
typedef struct
{
    t_Bool present;
    /* Vertical speed present */
    t_Real value;
    /* Vertical speed; metres/second */
} t_Vertical_Speed;

/* Pressure Altitude: */
typedef struct
{
    t_Bool present;
    /* Pressure Altitude present */
    t_Real value;
    /* Pressure Altitude; metres*/
} t_Pressure_Altitude;

/* UAV Operational status: */
typedef struct
{
    t_Bool present;
    /* UAV operational status present */
    t_Byte value;
    /* UAV Operational status */
} t_UAV_Operational_Status;

/* Coordinate System Type: */
typedef struct
{
    t_Bool present;
    /* Coordinate System Type present */
    t_Byte value;
    /* Coordinate System Type */
} t_Coordinate_System_Type;

/* Horizontal Accuracy: */
typedef struct
{
    t_Bool present;
    /* Horizontal Accuracy present */
    t_Byte value;
    /* Horizontal Accuracy */
} t_Horizontal_Accuracy;

/* Vertical Accuracy: */
typedef struct
{
    t_Bool present;
    /* Vertical Accuracy present */
    t_Byte value;
    /* Vertical Accuracy */
} t_Vertical_Accuracy;

/* Speed Accuracy: */
typedef struct
{
    t_Bool present;
    /* Speed Accuracy present */
    t_Byte value;
    /* Speed Accuracy */
} t_Speed_Accuracy;

/* timestamp: */
typedef struct
{
    t_Bool present;
    /* timestamp present */
    t_Real value;
    /* timestamp */
} t_Time_Stamp;

/* timestamp Accuracy: */
typedef struct
{
    t_Bool present;
    /* Speed Accuracy present */
    t_Byte value;
    /* Speed Accuracy */
} t_Timestamp_Accuracy;


typedef struct{
	t_Remote_ID remote_id;     					//唯一产品识别码(大端序)
	t_Real_Name_Mark real_name_mark;            //实名登记标志(大端序)
	t_Uav_Oper_Category  uac_oper_category;     //民用无人驾驶航空器系统运行类别
	t_Uav_Category  uav_category;               //民用无人驾驶航空器分类
	t_Rps_Location_Type  rps_location_type;     //民用无人驾驶航空器遥控站位置类型
	t_Coord_Position rps_coord_position;        //民用无人驾驶航空器遥控站位置
	t_Geom_Altitude  rps_altitude;              //民用无人驾驶航空器遥控站高度
	t_Coord_Position uav_coord_position;        //民用无人驾驶航空器位置
	t_Track_Angle track_angle;                  //航迹角
	t_Ground_speed ground_speed;                //地速
	t_Relative_Height relative_height;          //相对高度
	t_Vertical_Speed vertical_speed;            //垂直速度
	t_Geom_Altitude ground_height;              //大地高度
	t_Pressure_Altitude pressure_altitude;      //气压高度
	t_UAV_Operational_Status uav_oper_status;   //运行状态
	t_Coordinate_System_Type coord_sys_type;    //坐标系类型
	t_Horizontal_Accuracy   horizontal_accuracy; //水平精度
	t_Vertical_Accuracy vertical_accuracy;      //垂直精度
	t_Speed_Accuracy speed_accuracy;            //速度精度
	t_Time_Stamp   time_stamp;                  //时间戳
	t_Timestamp_Accuracy timestamp_accuracy;    //时间戳精度
} t_UAV_Remote_id;



//The beginning of the function
const char* get_base_path(void);
char* make_path(const char* subdir, const char* filename);
char* get_config_path(const char* filename);
char* get_data_path(const char* subpath);
void zLog(char *,...);//日志输出函数，输出到标准输出上（stdout）,(入口：日志内容)
int getUtcTod(void);//获取当天UTC时间（精确到毫秒级）,以int型返回
long getUtcMtime(void);//获取当前时间戳（13位long型毫秒级）,以long型返回
int getUtcStime(void);//获取当前时间戳（10位int型秒级）,以int型返回
int GetUtcCurStmp(char *);//获取当前时间戳（yyyymmddhhmmssmmmmmm）
char *getUtcStmp(void);//获取当前时间戳的函数（返回YYYY-MM-DD-HH:MM:SS.MMMMMM ）
long getMtime(void);//获取当前时间戳（13位long型毫秒级）,以long型返回
int getStime(void);//获取当前时间戳（10位int型秒级）,以int型返回
int GetCurStmp(char *);//获取当前时间戳（yyyymmddhhmmssmmmmmm）
char *getStmp(void);//获取当前时间戳的函数（返回YYYY-MM-DD-HH:MM:SS.MMMMMM ）
void getISODateTime(char *);//生成ISO的日期和时间（出口：char *） 格式：2025-10-31T08:15:30Z
void getAccurStmp(char *);//获取当前精确时间戳（yyyymmddhhmmssmmmmmmnnn）23位长
int getIPByHostName(char *,char *);//域名解析（入口：域名，出口：IP地址），成功返回0，失败返回-1
double kg_Sin(double);//正弦函数（入口：角度 返回值 ：返回正弦值）(对边长度与斜边长度的比值)
double kg_Cos(double);//余弦函数（入口：角度 返回值 ：返回余弦值）(邻边长度与斜边长度的比值)
double kg_Tan(double);//正切函数（入口：角度 返回值 ：返回正切值）(对边长度与邻边的比值)
double kg_aTan(double);//反正切函数（入口：正切值 返回值 ：返回度数）
double kg_Hypot(double, double);//已知两条直角边长度计算直角三角形的斜边长度（入口:直角边长度x，直角边长度y 返回值：斜边长度）
int kg_Ceil(double);//向上取整函数（见位就入，不是四舍五入，比如3.00001取整后就是4）（入口：浮点数 返回值：各上取整后的整数）
int kg_Floor(double);//向下取整函数（小数点后截断，不是四舍五入，比如3.00001取整后就是3）（入口：浮点数 返回值：各下取整后的整数）
double kg_Fabs(double);//取浮点数的绝对值函数（入口：浮点数 返回值 ：浮点数的绝对数）；
double kg_Fmod(double,double);//浮点数取余函数（入口：浮点型被除数，浮点型除数 返回值 ：浮点型的模）
double kg_Nexttoward(double,double);//趋向值函数，计算两个浮点数间下一个趋向值（入口：浮点数1，浮点数3 返回值：趋向的浮点2）
double getCircArcLen(double,double);//计算圆弧长（根据半径,角度计算）
//double kg_Div();//计算浮点数相除后的商与余数（入口：浮点型被除数，浮点型除数，出口：商 返回值：浮点型余数）
double kg_Fmax(double,double);//计算两个浮点数中最大的浮点数（入口：浮点数1，浮点数2 返回值：最大浮点数）
double kg_Fmin(double,double);//计算两个浮点数中最小的浮点数（入口：浮点数1，浮点数2 返回值：最小浮点数）
double kg_sqrt(double x);//计算平方根函数
double kg_pow(double,double);//计算N次主 函数，（入口：底数，指数）返回N次方的值
double angToRadians(double); //角度转弧度（入口：角度）返回弧度
double radiansToAng(double); //弧度转角度（入口：弧度）返回角度
int GetCurDate(char *);//获取当前日期（yyyymmdd）
int cvtUTCtimeToDate(int,char *,char *);//UTC绝对时间换成YYYYMMDD和HHMMSS(入口：UTC绝对时间 出口：日期,时间) 0-成功，否则失败
long trimChar(char *,long len);//将字符串中存在的特殊字符去除（入口：源串，源串长度），返回去除后的长度
void cvtISODate(char *,char *);//将yyyy-mm-dd转换成yyyymmdd
void cvtISOTime(char *,char *);//将hh:mm:ss转换成hhmmss
void cvtCDFDate(char *,char *);//将yyyymmdd转换成yyyy-mm-dd
void cvtCDFTime(char *,char *);//将hhmmss转换成hh:mm:ss
int countSep(char *,char *);//在字符串中查询分隔串后子串的个数（入口：字符串，分割串）,返回分割后子串的个数（a:b,返回2）
int countPreSep(char *,char *);//在字符串中查询分隔串后子串的个数（入口：字符串，分割串）,返回分割后子串的个数（/a/b,返回2）
int cutstrbysep(char *,int ,char *);//在字符串中根据分隔的个数取子串（入口：字符串，分割符序号数（从1 开始）出口：子串）0-成功，否则失败
int splitStr(char *,char *,int ,char *,int *);//在字符串中获取分隔串指定序号的子串（入口：字符串，分割串，子串序号（从1开始） 出口：分隔后的子串，子串的长度）,成功返回0
uint32_t hash_int(uint32_t );//对一个uint32_t值生成hash值（uint32_t）（入口：uint32_t）返回uint32_t hash值
uint32_t hash_string(const char *s);//对一个字符串生成hash值（uint32_t）（入口：char *）返回char * hash值

//redis for string
int ApndStrKey(char *,char *);//根据环境变量（REDISOMMCFG）给key追加字符串（入口：key、val值）成功返回key值追加后的长度，小于1失败
int GetKeyVal(char *,char *);//根据环境变量（REDISOMMCFG）获取指定的DB中的key的值（入口：key 出口：val值）成功返回0，否则失败
long GetIncrKey(char *);//根据环境变量（REDISOMMCFG）生成一个自增的key，并获取到+1后的值入口：DB、cfg、key）成功返回自增后的值，负值失败
int GenTranId(char *);//生成一个28位长的唯一序号，8位日期+20位顺序号拼成，成功返回0，否则为失败
int GenSeqNoId(char *);//生成一个18位的短序号，8位日期+10位顺序号拼成，失败为-1(基于redis的key)
int setRedisKey(char *,char *);//根据环境变量（REDISOMMCFG）取REDIS配置（入口：key,value）成功返回0，否则失败
int setExpiredRedisKey(char *,char *,int );//根据环境变量（REDISOMMCFG）取REDIS配置（入口：key,value,有效时间）成功返回0，否则失败
int RedisBRPOPList(char *,char *);//根据环境变量（REDISOMMCFG）取REDIS配置（入口：listname 出口：value）成功返回0，否则失败
int RedisLPUSHList(char *,char *);//根据环境变量（REDISOMMCFG）取REDIS配置（入口：listname,value）成功返回0，否则失败
int chkKeyExist(char *);//根据环境变量（REDISOMMCFG）取REDIS配置,检查KEY是否存在（入口：key）成功返回0，否则失败
int initSeqKey(char *);//根据环境变量（REDISOMMCFG）取REDIS配置,初始化key的值，如果KEY存在则退出，否则将KEY值初始化为1（入口：key）成功返回0，否则失败

redisContext *ConnectRedis();//连接redis（）返回的redisContex
int RedisCmdWithOut(redisContext *,char *);//执行redis命令（入口：redisContext * ,redis命令）成功返回0，否则失败
redisReply *RedisCmdWith(redisContext *,char *);//执行redis命令（入口：redisContext * ,redis命令）成功返回0，否则失败
int PubChlMsg(redisContext *,char *,char *);//向订阅的通道发布消息（入口：redisContext * ,通道名称,消息）成功返回0，否则失败
int SubScribeChl(redisContext *,char *);//连接订阅通道（入口：redisContext *，通道名称) 成功返回0，否则失败
int SubChlMsg(redisContext * ,char *);//订阅消息（入口：redisContext * 出口：消息）成功返回消息长度，否则失败
int LpushList(redisContext * ,char *,char *);//向redis的list从左边追加消息（入口：redisContext *,listname,value）成功返回0，否则失败
int BrpopList(redisContext * ,char *,char *);//从redis的list从右边读取消息（入口：redisContext *,listname 出口：value）成功返回0，否则失败
int addkey(redisContext *,char *,char *);//向redis里增加key(入口：redisContext *,key,value),成功返回0，否则失败
int zddkey(redisContext *,char *,double ,char *);//向redis的sort_set里增加key(入口：redisContext *,key,score,value),成功返回0，否则失败
int setkeyexpire(redisContext *,char *,int );//向redis的key增加过期时间(入口：redisContext *,key,second),成功返回0，否则失败
int getsetmin(redisContext *,char *,char *);//从redis的sort_set获取score最小的key(入口：redisContext *,key 出口：val),成功返回0，否则失败
int getval(redisContext *,char *,char *);//从redis的key中获取其值(入口：redisContext *,key 出口：val),成功返回0，否则失败
void freeRedisReply(redisReply *);//释放redis的redisReply资源
void freeRedis(redisContext *);//释放redis的资源，redisContext资源
//for 二进制 start
int LpushListBin(redisContext * ,char *,uint8_t *,int );//向redis的list从左边追加消息（入口：redisContext *,listname,二进制数组,长度 ）成功返回0，否则失败
int BrpopListBin(redisContext * ,char *,uint8_t *,int *);//从redis的list从右边读取消息（入口：redisContext *,listname 出口：二进制数组，长度）成功返回0，否则失败
//for 二进制 end

//for grid
//int getOneGridVertexBySeq(char *,float *x,float *y,float *xl,float *yl,char *);//输入一级网格编号，返回对应的网格顶点坐标及网格X边长和Y边长（单位：千米，精度6）,成功返回0，否则失败
//int getGridVertexBySeq(char *,float *x,float *y,float *xl,float *yl,char *);//输入除一级以外的网格编号，返回对应的网格顶点坐标及网格X边长和Y边长（单位：千米，精度6）,成功返回0，否则失败
int strChar(char *,char);//查找字符所对应的下标（从下标从1开始）（入口，字符串，字符）返回下标值 0:没找到
int calcGridXYLEN(float ,float ,float *,float *);//根据输入的纬度角度返回对应的X,Y边长（针对地球，单位千米，精度6位）成功返回0，否则失败
void getGridCoord(int ,int ,int *,int *);//转换网格坐标
void replaceCharABCD(char *,char *);//将字符串中A,B,C,D替换为对应的1，2，3，4
int getGridVertexBySeq(char *,int ,int ,int ,int ,float ,float,float,float,float *,float *,float *,float * );//根据除一级网格后的网格编号返回对应的坐标及所在网络的大小
//int cvtGridToLastLevel(char *,int ,int ,float,float,float *,float *);//根据网格编号计算网格坐标
void fiveProc(float ,float ,float *,float *);//将坐标转换成一级网格的坐标（入口：经度，纬度 出口：一级网格的经、纬度坐标）不考虑方位
//int genFirstGridNum(float ,float ,char *,char *);//根据坐标及方位计算一级网格号（入口：经度，纬度，方位（NE,NW,SE,SW），出口：一级网格号）
//int getCoordByGrid(char *,float *,float *,char *);//根据输入的网格编号定位到坐标（入口：网格ID 出口：经度，纬度,方位）成功返回0，否则失败

int chkFileExists(char *);//校验文件是否存在，存在返回0，否则不存在
int getFilename(char *,char *,char *);//从路径+文件名的字符串中拆分出path和ilename部分（入口：路径+文件名串，出口：filepath,filename）
int getFileRealPath(char *,char *);//获取文件的绝对路径（入口：文件名，出口：绝对路径）成功返回0，否则失败
long getFileSize(char *);//获取文件的大小（入口：路径+文件名串，）返回文件大小
long getFileContext(char *,char *);//获取文件内容（入口：文件名 出口：文件内容） 返回内容长度
int chkSubStrComSep(char *,char *);//查询子串是否为主串的子串，成功返回0，否则失败（入口：主串,子串）,分隔符为',',主串的形式为（,abc,def,kkk,）
void utcToLocal(int ,int ,int *,int *);//将UTC时间转换成本地日期和时间（入口：UTC-DATE,UTC-TIME(HOUR) 出口：本地日期，本地时间）按grib2的为例，时间（0，300，600，900）
void calcAirHeightByAtmAndTmp(int,float,int *);//根据气压+气温计算对应气压的高度（入口：气压，温度（K），出口：对应的高度(取整)）
void calcAirHeightByAtm(int,int *);//根据气压+气温计算对应气压的高度（入口：气压，温度（K），出口：对应的高度(取整)）
void calcIcV1(float,float,float *);//基于IC指数V1版本算法计算IC指数（入口：相对湿度，温度(K) 出口：ic指数）0-50：无积冰  50-80：中度积冰 ≥80：严重积冰
void calcIcV2(float,float,float,float *);//基于IC指数V2版本算法计算IC指数（入口：相对湿度，温度(K)，垂直速度 出口：ic指数）当垂直速度<=-0.2Pa/s时 当0<=ic指数<4：轻度结冰，4<=ic指数<7：中度结冰，ic指数>7：严重结冰，
int calcSCEM(float,float,float);//基于SCEM算法计算是否积冰（入口：相对湿度，温度(K)，垂直速度）返回1：有积冰 0无积冰
void calcWindSpeed(float ,float ,float *);//计算风速（入口：u分量，v分量 出口：风速）
void calcWindDir(float ,float ,float *);//计算风向（入口：u分量，v分量 出口：风向）
void dtdateCale(char *,int,char *);//计算指定日期的前一天（入口：指定的日期（YYYYMMDD），指定日期的前n天，出口：前n天日期(YYYYMMDD)）
void cvtUTCTime(int ,char *,char *);//将UTC的秒转换成日期YYYYMMDD和时间HHMMSS（入口：UTC的秒，出口：日期，时间）
int getDBcommCfg(char *,char *,char *,char *,char *,char *);//从指定的配置文件中读取DB的连接配置(配置文件名取env中的DBCOMMCFG 出口：host,port,timeout,dbnm,user,pswd) 成功返回0， 否则失败
int getRedisCfg(char *,char *,char *,char *,char *);//从配置文件读取redis配置信息（配置文件名取env中的REDISOMMCFG 出口：地址、端口、密码、超时时间、库号）
int getMqttCfg(char *,char *,char *,char *,char *,char *);//从配置文件读取MQTT配置信息（配置文件名取env中的MQTTOMMCFG 出口：地址、端口、用户，密码、主题,超时时间）
int getUdpCfg(char *,char *);//从环境变量UDPCOMMCFG取UDP报文配置(入口：port 出口：发布通道名),成功返回0，否则失败
int getTranCfg(char *,char *,char *,char *);//从环境变量UDPCOMMCFG取UDP报文配置(入口：channel名 出口：源报文格式标志，目标报文格式，目标MQTT出口主题),成功返回0，否则失败
void cvtDateToSTMP(char *,char *,time_t *);//将日期+时间转换为UTC时间戳（入口：日期(yyyymmdd)，时间(hhmmss) 出口：UTC时间戳）
void cvtUTCToCST(char *,char *,char *,char *);//将UTC日期转换为CST日期（入口：UTC日期(yyyymmdd)，UTC时间(hhmmss) 出口：CST日期(yyyymmdd)，CST时间(hhmmss)）
//for cinrad's comm-head
void getComHeadMagicNum(FILE *,int *);//魔数（INT）
void getComHeadMajorVer(FILE *,short *);//主版本号（SHORT）
void getComHeadMimVer(FILE *,short *);//次版本号（SHORT）
void getComHeadGenType(FILE *,int *);//文件类型（INT）
void getComHeadPrdType(FILE *,int *);//产品类型（INT）
//for cinrad's site
void getComSiteConf_stcode(FILE *,char *);//站号（CHAR*8）
void getComSiteConf_stname(FILE *,char *);//站点名称（CHAR*32）
void getComSiteConf_stlat(FILE *,float *);//纬度（FLOAT Degree）
void getComSiteConf_stlon(FILE *,float *);//经度（FLOAT Degree）
void getComSiteConf_anthght(FILE *,int *);//天线高度（INT 米）
void getComSiteConf_grdhght(FILE *,int *);//地面高度(INT 米)
void getComSiteConf_frequecy(FILE *,float *);//工作频率(FLOAT MHz)
void getComSiteConf_bwh(FILE *,float *);//水平波束宽度(FLOAT Degree)
void getComSiteConf_bwv(FILE *,float *);//垂直波束宽度(FLOAT Degree)
void getComSiteConf_radver(FILE *,int *);//RDA版本号(INT)
void getComSiteConf_radtyp(FILE *,short *);//雷达类型(SHORT)
void getComSiteConf_antgain(FILE *,short *);//天线增益(SHORT dB)
void getComSiteConf_tranfeedloss(FILE *,short *);//发射馈线损耗(SHORT dB)
void getComSiteConf_recvfeedloss(FILE *,short *);//接收馈线损耗(SHORT dB)
void getComSiteConf_otherloss(FILE *,short *);//其他损耗(SHORT dB)

//for cinrad's task
void getComTaskConf_tsknm(FILE *,char *);//任务名称（CHAR*32）
void getComTaskConf_tskdesc(FILE *,char *);//任务描述（CHAR*128）
void getComTaskConf_polartyp(FILE *,int *);//极化方式（INT）
void getComTaskConf_scantyp(FILE *,int *);//扫描任务类型（INT）
void getComTaskConf_pulwidth(FILE *,int *);//脉冲宽度（INT Nanosecond）
void getComTaskConf_scanst(FILE *,int *);//扫描开始时间（INT Second）
void getComTaskConf_cutnum(FILE *,int *);//扫描层数（INT ）
void getComTaskConf_hornoise(FILE *,float *);//水平通道噪声（FLOAT dBm）
void getComTaskConf_vernoise(FILE *,float *);//垂直通道噪声（FLOAT dBm）
void getComTaskConf_horcal(FILE *,float *);//水平通道标定值（FLOAT dB）
void getComTaskConf_vercal(FILE *,float *);//垂直通道标定值（FLOAT dB）
void getComTaskConf_hornoisetmp(FILE *,float *);//水平通道噪声温度（FLOAT K）
void getComTaskConf_vernoisetmp(FILE *,float *);//垂直通道噪声温度（FLOAT K）
void getComTaskConf_zdrcal(FILE *,float *);//ZDR标定偏差（FLOAT dB）
void getComTaskConf_phidpcal(FILE *,float *);//差分相移标定偏差（FLOAT Degree）
void getComTaskConf_ldrcal(FILE *,float *);//系统LDR标定偏差（FLOAT dB）

//for cinrad's cut(list)
void getComCutConf_procmode(FILE *,int,int *);//处理模式 (INT)
void getComCutConf_waveform(FILE *,int,int *);//波形类别 (INT)
void getComCutConf_PRF1(FILE *,int,float *);//脉冲重复频率1 (FLOAT Hz)
void getComCutConf_PRF2(FILE *,int,float *);//脉冲重复频率2 (FLOAT Hz)
void getComCutConf_dealmode(FILE *,int,int *);//速度退模糊方法 (INT)
void getComCutConf_azim(FILE *,int,float *);//方位角 (FLOAT Degree)
void getComCutConf_elev(FILE *,int,float *);//俯仰角 (FLOAT Degree)
void getComCutConf_stang(FILE *,int,float *);//起始角度 (FLOAT Degree)
void getComCutConf_edang(FILE *,int,float *);//结束角度 (FLOAT Degree)
void getComCutConf_angreso(FILE *,int,float *);//角度分辨率 (FLOAT Degree)
void getComCutConf_scanspd(FILE *,int,float *);//扫描速度 (FLOAT Deg/sec)
void getComCutConf_logreso(FILE *,int,int *);//强度分辨率 (INT 米)
void getComCutConf_dplreso(FILE *,int,int *);//多普勒分辨率 (INT 米)
void getComCutConf_maxrang1(FILE *,int,int *);//最大距离1 (INT 米)
void getComCutConf_maxrang2(FILE *,int,int *);//最大距离2 (INT 米)
void getComCutConf_strang(FILE *,int,int *);//起始距离 (INT 米)
void getComCutConf_sample1(FILE *,int,int *);//采样个数1 (INT)
void getComCutConf_sample2(FILE *,int,int *);//采样个数2 (INT)
void getComCutConf_phamode(FILE *,int,int *);//相位编码模式 (INT)
void getComCutConf_atmloss(FILE *,int,float *);//大气衰减 (FLOAT dB/km)
void getComCutConf_nyqspeed(FILE *,int,float *);//最大不模糊速度 (FLOAT m/s)
void getComCutConf_mommsk(FILE *,int,long *);//数据类型掩码 (LONG)
void getComCutConf_momsizemsk(FILE *,int,long *);//数据大小掩码 (LONG)
void getComCutConf_miscfiltermsk(FILE *,int,int *);//滤波设置掩码 (INT)
void getComCutConf_SQIthrd(FILE *,int,float *);//SQI门限 (FLOAT)
void getComCutConf_SIGthrd(FILE *,int,float *);//SIG门限 (FLOAT dB)
void getComCutConf_SCRthrd(FILE *,int,float *);//CSR门限 (FLOAT dB)
void getComCutConf_LOGthrd(FILE *,int,float *);//LOG门限 (FLOAT dB)
void getComCutConf_CPAthrd(FILE *,int,float *);//CPA门限 (FLOAT)
void getComCutConf_PMIthrd(FILE *,int,float *);//PMI门限 (FLOAT)
void getComCutConf_DPLOGthrd(FILE *,int,float *);//DPLOG门限 (FLOAT)
void getComCutConf_thrd(FILE *,int,char *);//阈值门限保留 (CAHR*4)
void getComCutConf_dBTmsk(FILE *,int,int *);//dBT质控掩码 (INT)
void getComCutConf_dBZmsk(FILE *,int,int *);//dBZ质控掩码 (INT)
void getComCutConf_velmsk(FILE *,int,int *);//速度质控掩码 (INT)
void getComCutConf_sptwidthmsk(FILE *,int,int *);//谱宽质控掩码 (INT)
void getComCutConf_DPmsk(FILE *,int,int *);//偏振量质控掩码 (INT)
void getComCutConf_mskresv(FILE *,int,char *);//质控掩码保留位 (12 Bytes)
void getComCutConf_scansync(FILE *,int,int *);//扫描同步标志 (INT)
void getComCutConf_direct(FILE *,int,int *);//天线运行方向 (INT)
void getComCutConf_grdcluclatyp(FILE *,int,short *);//地物杂波图类型 (SHORT)
void getComCutConf_grdcluflttyp(FILE *,int,short *);//地物滤波类型 (SHORT)
void getComCutConf_grdclufltnotwidth(FILE *,int,short *);//地物滤波宽度 (SHORT 0.1 m/s)
void getComCutConf_grdclufltwind(FILE *,int,short *);//滤波窗口类型 (SHORT)

//for cinrad's radil head(64头长)(list)
void getRadBlkRadial_rad_head_radistat(FILE *,int,int *);//径向头-径向数据状态 (INT)
void getRadBlkRadial_rad_head_spotblk(FILE *,int,int *);//径向头-消隐标志 (INT)
void getRadBlkRadial_rad_head_seqc(FILE *,int,int *);//径向头-序号 (INT)
void getRadBlkRadial_rad_head_radinum(FILE *,int,int *);//径向头-径向数 (INT)
void getRadBlkRadial_rad_head_elevnum(FILE *,int,int *);//径向头-仰角编号 (INT)
void getRadBlkRadial_rad_head_azim(FILE *,int,float *);//径向头-方位角 (FLOAT Degree)
void getRadBlkRadial_rad_head_elev(FILE *,int,float *);//径向头-仰角 (FLOAT Degree)
void getRadBlkRadial_rad_head_second(FILE *,int,int *);//径向头-秒 (INT Second)
void getRadBlkRadial_rad_head_micsecond(FILE *,int,int *);//径向头-微秒 (INT)
void getRadBlkRadial_rad_head_lenofdata(FILE *,int,int *);//径向头-数据长度 (INT)
void getRadBlkRadial_rad_head_momnum(FILE *,int,int *);//径向头-数据类别数量 (INT)
void getRadBlkRadial_rad_head_horestnose(FILE *,int,short *);//径向头-径向的水平估计噪声 (SHORT)
void getRadBlkRadial_rad_head_verestnose(FILE *,int,short *);//径向头-径向的垂直估计噪声 (SHORT)
void getRadBlkRadial_rad_head_ziptyp(FILE *,int,char *);//径向头-压缩类型 (CHAR 1)

//for cinrad's radil block head(32头长)(list)
void getRadBlkRadial_rad_blk_datatyp(FILE *,int,int *);//径向块-数据类型 (INT)
void getRadBlkRadial_rad_blk_scale(FILE *,int,int *);//径向块-比例 (INT)
void getRadBlkRadial_rad_blk_offset(FILE *,int,int *);//径向块-偏移 (INT)
void getRadBlkRadial_rad_blk_binlen(FILE *,int,short *);//径向块-库字节长度 (SHORT)
void getRadBlkRadial_rad_blk_flag(FILE *,int,short *);//径向块-标志 (SHORT)
void getRadBlkRadial_rad_blk_length(FILE *,int,int *);//径向块-长度 (INT)

//for cinrad's radil block data(list)
long getRadBlkRadial_rad_blk_data1(FILE *,int,uint8_t *);//径向块-数据 (uint8_t)
long getRadBlkRadial_rad_blk_data2(FILE *,int,short *);//径向块-数据 (short)

//for calc rad bin's coord
void calcRadBinCoord(float,float,float,float,int,int,float *,float *,int *);//根据雷达坐标和库点距离计算库点坐标（入口：经度，纬度，方位角，仰角，雷达高度，径向距离 出口：库点经度，库点纬度，库点高度（取整））
int calcZR0(int );//根据反射因子计算普通降水率（入口：滤波后反射率），返回降水率（mm/h）
int calcZR1(int );//根据反射因子计算强对流降水或暴雨（入口：滤波后反射率），返回降水率（mm/h）
int calcZR2(int );//根据反射因子计算冰雹（入口：滤波后反射率），返回降水率（mm/h）
void calcWindU(int val,float az,float ele,float *v,float *w);//根据径向速度、方位角、仰角计算风速、风向（入口：径向速度、方位角、仰角 出口：风速、风向）


//坐标转换
void polCoord2CarCoord(double ,double ,double *,double *);//极坐标转笛卡尔坐标（入口：半径,方位角 出口：横轴坐标，竖轴坐标）
void carCoord2polCoord(double ,double ,double *,double *);//笛卡尔转极坐标（入口：横轴坐标，竖轴坐标 出口：半径,方位角）
void polCoord2WGSCoord(double ,double ,double ,double ,double *,double *);//极坐标转WGS84坐标（入口：极点经度，极点纬度，半径(米),方位角 出口：经度，纬度）  
void carCoord2WGSCoord(double ,double ,double ,double ,double ,double *,double *);//笛卡尔坐标转WGS84坐标（入口：经度，纬度，横轴坐标，竖轴坐标,单位坐标点与距离（米）的比例 出口：经度，纬度）
//void WGSCoord2carCoord(double ,double ,double ,double ,double ,double *,double *);//WGS84坐标转笛卡尔坐标（入口：左上经度，左上纬度，经度，纬度,笛卡尔坐标与经纬度比例 出口：横轴坐标，竖轴坐标）
void calcBoundRect4VertsWGSCoord(double ,double ,double ,double *,double *,double *,double *,double *,double *,double *,double *);//中心点纬度，中心点经度，半径，返回外接圆正方形的四个角的坐标（左上纬度，左上经度，右上纬度，右上经度，右下纬度，右下经度，左下纬度，左下经度）
void calcInscrRect4VertsWGSCoord(double ,double ,double ,double *,double *,double *,double *,double *,double *,double *,double *);//中心点纬度，中心点经度，半径，返回内接圆正方形的四个角的坐标（四条边分别与经，纬度线平行）（左上纬度，左上经度，右上纬度，右上经度，右下纬度，右下经度，左下纬度，左下经度）


//for hdf5 api
int getObjectInfo(char *,char *,int *);//获取对象的信息(入口：文件名，对象名称 出口：对象类型)   成功返回0， 否则失败
int getAttrType(char *,char *,char *,int *,int *,int *,int *);//从指定的hdf5文件中读取指定属性的值的类型信息，包括：数据类型，数据宽度，数据成员个数（大于1的说明是数组）（入口：文件 ，属性路径名，属性 出口：属性值的类型，宽度，成员个数，属性值长度) 0-成功  否则失败
int getAttrLBE(char * , char * , char * ,int *);//从指定的hdf5文件中读取指定属性的值的类型信息(入口：文件 ，属性路径名，属性 出口：数据集的大小端标志(0:BE,1:LE))，0-成功  否则失败
int getAttrVal(char * , char * , char *,void *);//从指定的hdf5文件中读取指定属性的值的类型信息(入口：文件 ，属性路径名，属性，属性值的类型，宽度，成员个数，属性值长度 出口：属性值) 成功返回0，否则失败
int getDataSetType(char *,char *,int *,int *,int *,int *);//从指定的hdf5文件中读取数据集的数据类型(入口：文件 ，数据集路径 出口：数据集的类型，宽度，成员个数，数据集值长度)返回：0-成功  否则失败
int getDataSetLBE(char *,char *,int *);//从指定的hdf5文件中读取数据集的数据类型(入口：文件 ，数据集路径 出口：数据集的大小端标志)返回：0-成功  否则失败
int getDataSetVal(char *,char *,void *);//从指定的hdf5文件中读取数据集的数据类型(入口：文件 ，数据集路径 出口：数据值 )返回：0-成功  否则失败

int crtPoxMq(char *,int );//生成或连接POSIX MQ（入口：队列名(不用加/，由函数内部自己加)，阻塞标识（0-阻塞 1-不阻塞））成功返回MQDS，负值失败
int sndPoxMq(int ,char *,int );//向指定的POSIX MQ队列里发送消息（入口：MQDS，消息体，消息长度）成功返回0，负值失败
int rcvPosMq(int ,char *,int *);//从指定的POSIX MQ队列里读取消息（入口：MQDS 出口：接收缓冲区，接收长度），成功返回消息0，负值失败
int freePosMq(char *,int);//释放POSIX MQ资源(入口：队列名，MQDS)成功返回0，否则失败
int CallPthreadDetachMutil(void *,void *,int);//主要写一个多线程函数(分离子线程)，并初始化一个互斥锁，线程间互斥由线程自己控制（入口：被调函数指针 函数入口参数，并发线程个数）
int CallPthreadMutil(void *,void *,int);//主要写一个多线程函数，并初始化一个互斥锁，线程间互斥由线程自己控制（入口：被调函数指针 函数入口参数，并发线程个数）


//for base64 start
int	bas64_encode(const char *src, int len, char *dst, int dstlen);//将明文转为base64(入口：原串，原串长度 出口：目标串，目标串缓冲区空间长度)
int	bas64_decode(const char *src, int len, char *dst, int dstlen);//将base64转为明文(入口：原串，原串长度 出口：目标串，目标串缓冲区空间长度)
int	bas64_enc_len(int srclen);//根据源串长度转换成转码后的长度（明文串长度）
int	bas64_dec_len(int srclen);//根据源串长度转换成解码后的长度（转码串长度）
//for base64 end

//for udp socket start(主要用于32K以下报文的发送)
int createUdpSvr(char *,int );//创建udp服务端（入口：主机地址，端口 ）返回socket描述符
int createUdpClt(char *,int ,char *);//创建udp客户端（入口：主机地址，端口 发送的msg ）返回发送的字节数，否则失败
void *udpClose(int );//关闭udp的socket描述符(入口:socket描述符)
//for udp socket end
//for tcp socket start
int createTcpSvr(char *,int );//创建tcp服务端（入口：主机地址，端口 ）返回socket描述符，正数成功，否则失败
int createTcpClt(char *,int );//创建tcp客户端（入口：主机地址，端口 ）返回已连接的socket描述符，正数成功，否则失败
int readfd(int ,char *);//接收消息（入口：socket描述符，出口：接收到的报文）成功返回读取的报文长度 正数成功，否则失败
int sendfd(int ,char *,int );//发送消息（入口：socket描述符，要发送的报文，报文长度）成功返回已发送的报文长度，正数成功，否则失败
void *tcpClose(int );//关闭tcp的socket描述符(入口:socket描述符)
//for tcp socekt end

void calc2DWGSCoordDist(double ,double ,double ,double ,double *);//（WGS84坐标）计算两个坐标点间的距离（米）（入口：第一个点的经度，纬度，第二个点的经度，纬度 出口：距离）
void calc2DWGSCoordDistFRAzi(double ,double ,double ,double ,double *,double *,double *);//（WGS84坐标）计算两个坐标点间的距离（米），正方位角，反方位角（入口：第一个点的经度，纬度，第二个点的经度，纬度 出口：距离，正方位角，反方位角）
void calc2DWGSCoordByDistFWDAzi(double ,double ,double ,double ,double *,double *,double *);//（WGS84坐标）根据第一个点的坐标及第二个点的方位角和与第一个点的距离（米），计算第二个点的坐标和反方位角（入口：第一个点的经度，纬度，距离，正方位角 出口：第二个点的经度，纬度，反方位角）
void calc2DWGSCoordByLine(double ,double ,double ,double ,double *,double *,double *);//（WGS84坐标）用于计算测地线上的点的坐标（入口：线起始点的经度，纬度，下一点的距离，线的方位角 出口：下一点的经度，纬度， 反方位角）功能类似于calc2DWGSCoordByDistFWDAzi()函数
//计算两点间的点迹-start
void calcMoveTraceCoordNumBySpd(double ,double ,double, double ,double,int *,double *);//计算两个坐标点间在一定的速度和时间步长（秒）下经过的点数（入口：第一点的经度、纬度，第二点的经度、纬度，速度（米/秒）  出口：步长数，方位角）返回经过的点数
void calcMoveTraceCoordArryBySpd(double ,double ,double, double ,double,double *,double *);//计算两个坐标点间在一定的速度和时间步长（秒）下经过的点数（入口：第一点的经度、纬度，第二点的经度、纬度，速度（米/秒）出口：经度数组，纬度数组）
//void calcMoveTraceCoordByDist(double ,double ,double, double ,double,int,double *,double *);////根据一点的坐标计算距离和方位角对应的点的坐标（入口：第一点的经度、纬度，距离（米）、方们角，出口：经度，纬度）

//计算两点间的点迹-end

//插值函数
double bilinear_interpolation(double ,double ,double ,double ,double ,double ,double ,double ,double ,double);//计算双线插值的函数（入口，要插值的坐标X,Y，左上角点的坐标X,Y,Z值,右下角点的坐标X,Y,Z值，右上角Z值，左下角Z值）返回要插值的坐标X,Y的Z值
double Ylinear_interpolation(double ,double ,double ,double ,double);//计算线性插值的函数(已知X，求Y的值)（入口，要插值的坐标X，第一个点的坐标X,Y值,第一个点的坐标X,Y值）返回要插值的坐标X对应Y的值
double Xlinear_interpolation(double ,double ,double ,double ,double);//计算线性插值的函数(已知Y，求X的值)（入口，要插值的坐标Y，第一个点的坐标X,Y值,第一个点的坐标X,Y值）返回要插值的坐标Y对应X的值
 
//for ads-b start for df17
int8_t getModelSDF(uint8_t* );//取ModeleS报文中DF标志（ModeleS二进制报文），返回DF标志（uint8_t） 失败-1
int8_t getModelSCA(uint8_t* );//取ADSB报文中CA标志（ModeleS二进制报文），返回CA标志（uint8_t） 失败-1
int32_t getModelSICAO(uint8_t* );//取ADSB报文中ICAO标志（ModeleS二进制报文），返回ICAO标志（uint32_t） 失败-1
int8_t getModelSTC(uint8_t* );//取ADSB报文中TC标志（ModeleS二进制报文），返回TC标志（uint8_t） 失败-1
//for Airborne position start (9 <= tc <= 18) 和(20 <= tc <= 22)
int8_t getModelSSS(uint8_t* );//取ADSB报文中SS标志（ModeleS二进制报文），返回SS标志（uint8_t）失败-1
int8_t getModelSSAF(uint8_t* );//取ADSB报文中SAF标志（ModeleS二进制报文），返回SAF标志（uint8_t）失败-1
int8_t getModelSQ(uint8_t*);//取ADSB报文中Q位值(0/1)（ModeleS二进制报文），返回Q标志（uint8_t）失败-1
int16_t getModelSAlt(uint8_t*);//取ADSB报文中海拔高度（ModeleS二进制报文），返回海拔高度（unsigned short）(当TC=9-18为气压高 20–22为GPS高度) 失败-1
int8_t getModelSTM(uint8_t*);//取ADSB报文中Time位值(0/1)（ModeleS二进制报文），返回Time标志（uint8_t）失败-1
int8_t getModelSCPR(uint8_t*);//取ADSB报文中奇偶位值(0/1)（ModeleS二进制报文），返回CPR标志（uint8_t）失败-1
int32_t getModelSLaty(uint8_t*);//取ADSB报文中纬度（ModeleS二进制报文），返回纬度（uint32_t）失败-1
int32_t getModelSLonx(uint8_t*);//取ADSB报文中经度（ModeleS二进制报文），返回经度（uint32_t）失败-1
//for Airborne position end
//for Surface position start (5 <= tc <= 8)
int8_t getModelSGrdMOV(uint8_t*);//取ADSB报文中移动速度(0-127 0=available 1=stop 其它都代表速度映射码) 失败-1
int8_t getModelSGrdTrkSta(uint8_t*);//取ADSB报文中地面轨迹状态（0=Invalid 1=Valid） 失败-1
double getModelSGrdTrk(uint8_t*);//取ADSB报文中地面轨迹方位角（ModeleS二进制报文）失败-1
int8_t getModelSGrdTM(uint8_t*);//取ADSB报文中Time位值(0/1)（ModeleS二进制报文），返回Time标志（uint8_t）失败-1
int8_t getModelSGrdCPR(uint8_t*);//取ADSB报文中奇偶位值(0/1)（ModeleS二进制报文），返回CPR标志（uint8_t）失败-1
//for Surface position end
//for Airborne velocity start （tc=19）
int8_t getModelSAirST(uint8_t*);//取ADSB报文中sub-type值(0/1)（ModeleS二进制报文），返回ST标志（uint8_t）失败-1
int8_t getModelSAirIC(uint8_t*);//取ADSB报文中IC值(0/1)（ModeleS二进制报文），返回IC标志（uint8_t）失败-1
int8_t getModelSAirIFR(uint8_t*);//取ADSB报文中IFR的标志值(0/1)（ModeleS二进制报文），返回IFR标志（uint8_t）失败-1
int8_t getModelSAirSBVR(uint8_t*);//取ADSB报文中Source bit for vertical rate值（0: GNSS, 1: Barometer）(ModeleS二进制报文)，返回SBVR标志（uint8_t）失败-1
int8_t getModelSAirSVR(uint8_t*);//取ADSB报文中Sign bit for vertical rate值（0: Up, 1: Down）(ModeleS二进制报文)，返回SVR标志（uint8_t）失败-1
int8_t getModelSAirVR(uint8_t*);//取ADSB报文中Vertical rate值(ModeleS二进制报文)，返回VR标志（uint8_t）失败-1
int getModelSAirVS(uint8_t*);//根据报文要素计算垂直速度(ModeleS二进制报文)，返回垂直速度（ 单位：ft/min）失败-1
int8_t getModelSAirSDIF(uint8_t*);//取ADSB报文中Sign bit for GNSS and Baro altitudes difference值（0: GNSS alt above Baro alt 1: GNSS alt below Baro alt）(ModeleS二进制报文)，返回SBVR标志（uint8_t）失败-1
int8_t getModelSAirDALT(uint8_t*);//取ADSB报文中Difference between GNSS and Baro altitudes值（0: Up, 1: Down）(ModeleS二进制报文)，返回SBVR标志（uint8_t）失败-1
int8_t getModelSAirDEW(uint8_t*);//取ADSB报文中Direction for E-W velocity component值（0: from West to East, 1: from East to West）(ModeleS二进制报文)，返回DEW标志（uint8_t）失败-1
int8_t getModelSAirVEW(uint8_t*);//取ADSB报文中East-West velocity component值（All zeros: no information available;Sub-type 1: Speed = Decimal value - 1;Sub-type 2: Speed = 4 x (Decimal value - 1);Unit: Knots）(ModeleS二进制报文)，返回VEW标志（uint8_t）失败-1
int8_t getModelSAirDNS(uint8_t*);//取ADSB报文中Direction for N-S velocity component值（0: from South to North;1: from North to South）(ModeleS二进制报文)，返回DNS标志（uint8_t）失败-1
int8_t getModelSAirVNS(uint8_t*);//取ADSB报文中North-South velocity component值（All zeros: No information available;Sub-type 1: Speed = Decimal value - 1;Sub-type 2: Speed = 4 x (Decimal value - 1);Unit: Knots）(ModeleS二进制报文)，返回VNS标志（uint8_t）失败-1
//for Airborne velocity end
//for Aircraft identification and category start
int8_t getModelSAC(uint8_t*);//取ADSB报文中飞机类别（ModeleS二进制报文），返回飞机类别（uint8_t）失败-1
void getModelSCallSign(uint8_t*,char *);//取ADSB报文中飞机呼号（ModeleS二进制报文），返回飞机呼号（uint32_t）失败-1
//for Aircraft identification and category end
//for Aircraft operation status start
//for Aircraft operation status end
int decodeCPR(int ,int ,int ,int ,int ,int,double *,double *);//全局解析法解析CPR的值（入口：偶数经度CPR、偶数纬度CPR、偶数时间戳，奇数经度CPR、奇数纬度CPR、奇数时间戳）成功返回0 否则返回-1
int cprModFunction(int a, int b);//始终为正的取模运算，用于 CPR 解码(入口：除数，被除数 ) 返回模数
int cprNLFunction(double lat);//NL 函数使用了来自 1090-WP-9-14 的预计算表，根据纬度计算经度区块号（入口：纬度）返回对应区块号
int cprNFunction(double lat, int isodd);//根据奇偶数和纬度计算经度区块下标（入口：纬度 ,奇偶标志）返回对应区块号下标
double cprDlonFunction(double lat, int isodd);//根据奇偶数和纬度计算经度区块个数（入口：纬度 ,奇偶标志）返回对应区块个数
int hexstr2uint8Arry(char *,uint8_t *);//16进制串转换成uint8_t数组（入口：16进制串（2位一组）出口：uint8_t数组）返回数组个数

uint32_t encodeLatitude(double );//纬度转码函数,将double型纬度转换成ADS-B的int型（ 入口：纬度) 返回转换后整型的纬度 
uint32_t encodeLongitude(double  );//经度转码函数,将double型经度转换成ADS-B的int型（ 入口：经度，纬度) 返回转换后整型的经度
uint16_t encodeAltitude(double );//高度转码函数,将double型高度转换成ADS-B的short型（ 入口：高度) 返回转换后short型的高度(缩小了25倍)
void generateADSBMessage(EncADSBMessage * , uint32_t , double , double , int );//将报文信息转换成ADS-B格式的报文（入口：icao,纬度，经度，高度，出口：EncADSBMessage结构体）
void encodeADSBMessage(EncADSBMessage * , uint8_t * );//将EncADSBMessage结构体中的数据转换成二进制ads-b原始报文（入口：EncADSBMessage结构体 出口：int型数组）
double decodeLatitude(uint32_t );//纬度解码函数,将ADS-B的int型纬度转换成原始的double型（ 入口：纬度) 返回转换后的double型的纬度
double decodeLongitude(uint32_t );//经度解码函数,将ADS-B的int型经度转换成原始的double型（ 入口：经度) 返回转换后的double型的经度
double decodeAltitude(uint16_t );//高度解码函数,将ADS-B的short型高度转换成原始的double型（ 入口：高度) 返回转换后的short型的高度
void parseADSBMessage(uint8_t * , DecADSBMessage * );//将二进制ads-b原始报文数据转换成EncADSBMessage结构体中（入口：int型数组 出口：EncADSBMessage结构体）
uint32_t encodeCprLatitude(double );//纬度转码函数,将double型纬度转换成ADS-B的int型（ 入口：纬度) 返回转换后整型的纬度 
uint32_t encodeCprLongitude(double  );//经度转码函数,将double型经度转换成ADS-B的int型（ 入口：经度，纬度) 返回转换后整型的经度
uint16_t encodeCprAltitude(double );//高度转码函数,将double型高度转换成ADS-B的short型（ 入口：高度) 返回转换后short型的高度(缩小了25倍)
double decodeCprLatitude(uint32_t );//纬度解码函数,将ADS-B的int型纬度转换成原始的double型（ 入口：纬度) 返回转换后的double型的纬度
double decodeCprLongitude(uint32_t );//经度解码函数,将ADS-B的int型经度转换成原始的double型（ 入口：经度) 返回转换后的double型的经度
double decodeCprAltitude(uint16_t );//高度解码函数,将ADS-B的short型高度转换成原始的double型（ 入口：高度) 返回转换后的short型的高度
int parseADSBmsg(uint8_t *msg,int len,t_Adsb_msg *adsbs);//ADSB报文DF17类型解析主函数（入口：uint8_t的数组报文、报文长度 出口：t_Adsb_msg结构体）成功返回0，失败返回-1
int getADSBdf(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回DF值，失败返回-1
int getADSBca(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回CA值，失败返回-1
int getADSBaddr(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回ICAO address值(int)，失败返回-1
int getADSBicao(t_Adsb_msg *adsbs,char *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：ICAO address(string,最长6位)）成功返回0，失败返回-1
int getADSBtc(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Type code，失败返回-1
int getADSBcs(t_Adsb_msg *adsbs,char *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：call sign(最长8位)）成功返回0，失败返回-1
int getADSBwtc(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Wake vortex category，失败返回-1
int getADSBss(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Surveillance status，失败返回-1
int getADSBsaf(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Single antenna flag，失败返回-1
int getADSBq(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Q bit，失败返回-1
int getADSBalt(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：altitude）成功返回0 unit:meters，失败返回-1
int getADSBtim(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Time (Airborne position)，失败返回-1
int getADSBcpr(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回CPR Format (Airborne position + Surface position)，失败返回-1
int getADSBlat(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Encoded latitude (Airborne position + Surface position)，失败返回-1
int getADSBlon(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Encoded longitude (Airborne position + Surface position)，失败返回-1
int getADSBmov(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Movement (Surface position)，失败返回-1
int getADSBs(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Status for ground track (Surface position)，失败返回-1
int getADSBtrk(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Ground track unit:degrees (Surface position)，失败返回-1
int getADSBt(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Time (Surface position)，失败返回-1
int getADSBst(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Sub-type (Airborne velocity) ，失败返回-1
int getADSBic(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Intent change flag  (Airborne velocity)  ，失败返回-1
int getADSBifr(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回IFR capability flag  (Airborne velocity) ，失败返回-1
int getADSBnucv(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Navigation uncertainty category for velocity   (Airborne velocity) ，失败返回-1
int getADSBvrs(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Source bit for vertical rate (Airborne velocity) ，失败返回-1
int getADSBsvr(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Sign bit for vertical rate (Airborne velocity) ，失败返回-1
int getADSBvr(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：Vertical rate (Airborne velocity)）成功返回0, unit:meters/min，失败返回-1
int getADSBsdif(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Sign bit for GNSS and Baro altitudes difference (Airborne velocity), 失败返回-1
int getADSBdalt(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Difference between GNSS and Baro altitudes unit:meters (Airborne velocity), 失败返回-1
int getADSBdew(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Direction for E-W velocity component Sub-type=1,2(ground speed) (Airborne velocity)，失败返回-1
int getADSBvew(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：East-West velocity component  Sub-type=1,2(ground speed) unit:meters/second）成功返回0，失败返回-1
int getADSBdns(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Direction for N-S velocity component Sub-type=1,2(ground speed) (Airborne velocity)，失败返回-1
int getADSBvns(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：North-South velocity component Sub-type=1,2(ground speed) unit:meters/second）成功返回0，失败返回-1
int getADSBsh(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Status bit for magnetic heading Sub-type=3,4(air speed), 失败返回-1
int getADSBhdg(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：Magnetic heading Sub-type=3,4(air speed) unit:degree ）成功返回0，失败返回-1
int getADSBavt(t_Adsb_msg *adsbs);//从ADSB报文中获取值（入口：t_Adsb_msg结构体）成功返回Airspeed type Sub-type=3,4(air speed), 失败返回-1
int getADSBas(t_Adsb_msg *adsbs,double *);//从ADSB报文中获取值（入口：t_Adsb_msg结构体 出口：Airspeed Sub-type=3,4(air speed) unit:meters/second ) ）成功返回0，失败返回-1

int initADSBlist(t_AirCraft **);//初始化t_AirCraft结构体链表（默认初始化500个(0-499)），成功返回0，失败返回-1；
int findADSBlistByMember(t_AirCraft *hlist,int member,t_AirCraft **node);//根据输入的member查询返回对成员节点的地址(入口：t_AirCraft头地址，member id 出口：对应节点的node地址) 成功返回0，否则为失败
int findADSBlistByAddr(t_AirCraft *hlist,int icao,t_AirCraft **node);//根据输入的icao addr查询返回对成员节点的地址(入口：t_AirCraft头地址，icao addr 出口：对应节点的node地址) 成功返回0，否则为失败
int chkADSBlistAddr(t_AirCraft *hlist,int icao);//根据输入的icao addr查询链表中是否存在该icao addr(入口：t_AirCraft头地址，icao addr ) 查询成功返回icao addr对应节点的member，否则为失败
int addADSBlistAddr(t_AirCraft *hlist,int icao);//新增链表icao addr(入口：t_AirCraft头地址，icao addr ) 成功返回链表的member，负值为失败
int addADSBlistCs(t_AirCraft *hlist,int icao,char *callsign);//新增链表icao addr(入口：t_AirCraft头地址，icao addr,callsign ) 成功返回链表的member，负值为失败
int modADSBlistAddr(t_AirCraft *hlist,int icao,double alt,double speed,double track,long messages,int cpr,int lat,int lon);//修改增链表节点icao addr(入口：t_AirCraft头地址，icao addr ) 成功返回0,计算奇偶报文完成返回1，负值为失败
int getADSBlistCoor(t_AirCraft *hlist,int icao,double *alt,double *lon,double *lat);//根据icao addr读取链表(入口：t_AirCraft头地址，icao addr 出口：altitude,longitude,latitude) 成功返回链表0，负值为失败
int dltADSBlistAddr(t_AirCraft *hlist,int icao);//删除链表节点icao addr(入口：t_AirCraft头地址，icao addr ) 成功返回0，负值为失败
//for ads-b end for df17
//for DF17->CAT021 start
int initI021(uint8_t *);//初始化CAT021结构并初始化SFPEC（入口：uint8_t数组）成功返回数组下标，失败返回-1
int covI021_010(uint8_t *,uint8_t,uint16_t);//Data Source Identification(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_040(uint8_t *,uint8_t,uint16_t);//Target Report Descriptor(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_030(uint8_t *,uint8_t,uint32_t);//Time of Day(fixed length:3)(入口：uint8_t数组，偏移pos,值（uint32_t）)成功返回数组下标，失败返回-1
int covI021_130(uint8_t *,uint8_t,int,int);//Position in WGS-84 co-ordinates(fixed length:8)(入口：uint8_t数组，偏移pos,lon值（int）,lat值（int）)成功返回数组下标，失败返回-1
int covI021_080(uint8_t *,uint8_t,uint32_t);//Target Address(fixed length:3)(入口：uint8_t数组，偏移pos,值（uint32_t）)成功返回数组下标，失败返回-1
int covI021_140(uint8_t *,uint8_t,t_Si16);//Geometric Altitude(fixed length:2)(入口：uint8_t数组，偏移pos,值（t_Si16）)成功返回数组下标，失败返回-1
int covI021_090(uint8_t *,uint8_t,uint16_t);//Figure of Merit(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_210(uint8_t *,uint8_t,uint8_t);//Link technology(fixed length:1)(入口：uint8_t数组，偏移pos,值（uint8_t）)成功返回数组下标，失败返回-1
int covI021_230(uint8_t *,uint8_t,t_Si16);//Roll Angle(fixed length:2)(入口：uint8_t数组，偏移pos,值（t_Si16）)成功返回数组下标，失败返回-1
int covI021_145(uint8_t *,uint8_t,t_Si16);//Flight Level(fixed length:2)(入口：uint8_t数组，偏移pos,值（t_Si16）)成功返回数组下标，失败返回-1
int covI021_150(uint8_t *,uint8_t,uint16_t);//Air Speed(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_151(uint8_t *,uint8_t,uint16_t);//True Air Speed(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_152(uint8_t *,uint8_t,uint16_t);//Magnetic Heading(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_155(uint8_t *,uint8_t,uint16_t);//Barometric Vertical Rate(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_157(uint8_t *,uint8_t,uint16_t);//Geometric Vertical Rate(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_160(uint8_t *,uint8_t,int);//Ground Vector(fixed length:4)(入口：uint8_t数组，偏移pos,值（int）)成功返回数组下标，失败返回-1
int covI021_165(uint8_t *,uint8_t,t_Byte **,int);//Rate of Turn(Variable length:1)(入口：uint8_t数组，t_Byte数组，t_Byte数组长度)成功返回数组下标，失败返回-1
int covI021_170(uint8_t *,uint8_t,t_Byte **,int);//Target Identification(fixed length:6)(入口：uint8_t数组，偏移pos,数组t_Byte,t_Byte数组长度int)成功返回数组下标，失败返回-1
int covI021_095(uint8_t *,uint8_t,t_Byte **,int);//Velocity Accuracy(fixed length:1)(入口：uint8_t数组，偏移pos,数组t_Byte,t_Byte数组长度int)成功返回数组下标，失败返回-1
int covI021_032(uint8_t *,uint8_t,t_Byte);//Time of day accuracy(fixed length:1)(入口：uint8_t数组，偏移pos,值（uint8_t）)成功返回数组下标，失败返回-1
int covI021_200(uint8_t *,uint8_t,t_Byte);//Target Status(fixed length:1)(入口：uint8_t数组，偏移pos,值（uint8_t）)成功返回数组下标，失败返回-1
int covI021_020(uint8_t *,uint8_t,t_Byte);//Emitter Category(fixed length:1)(入口：uint8_t数组，偏移pos,值（t_Byte）)成功返回数组下标，失败返回-1
int covI021_220(uint8_t *,uint8_t,t_Byte **,int);//Met report(Compound data:1)(入口：uint8_t数组，偏移pos,t_Byte数组 ，t_Byte数组长度)成功返回数组下标，失败返回-1
int covI021_146(uint8_t *,uint8_t,uint16_t);//Intermediate State Selected Altitude(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_148(uint8_t *,uint8_t,uint16_t);//Final State Selected Altitude(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_110(uint8_t *,uint8_t,t_Byte **,int);//Trajectory Intent(Compound data:1)(入口：uint8_t数组，偏移pos,t_Byte数组，t_Byte数组长度)成功返回数组下标，失败返回-1
int covI021_070(uint8_t *,uint8_t,uint16_t);//Mode 3/A Code in Octal Representation(fixed length:2)(入口：uint8_t数组，偏移pos,值（uint16_t）)成功返回数组下标，失败返回-1
int covI021_131(uint8_t *,uint8_t,t_Byte);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（t_Byte）)成功返回数组下标，失败返回-1
int mergI021(t_Adsb_msg *,uint8_t *,uint8_t *);//merge cat021 message(cat+len+binarry)(入口：t_AirCraft * 出口：uint8_t数组,数组长度uint8_t*)成功返回0，失败返回-1
//for DF17->CAT021 end
//for xml start
int xmlPathIsEmpty(char *,int ,char *);//校验定的path是否为空，（入口：xml报文，报文长度，xml路径 ）为空返回1，否则为0
int xmlPathGetLen(char *,int ,char *);//返回xml指定的路径的字符串值的长度（入口：xml报文，报文长度，xml路径 ）返回路径对应值的长度
int xmlPathParse(char *,int ,char *,char *);//返回xml指定的路径节点的字符串值（入口：xml报文，报文长度，xml路径 出口：对应路径的值）
int xmlENPathIsEmpty(char *,int ,char *);//校验定的path是否为空，（入口：xml报文，报文长度，xml路径 ）为空返回1，否则为0
int xmlENPathGetLen(char *,int ,char *);//返回xml指定的路径的字符串值的长度（入口：xml报文，报文长度，xml路径 ）返回路径对应值的长度
int xmlENPathParse(char *,int ,char *,char *);//返回xml指定的路径节点的字符串值（入口：xml报文，报文长度，xml路径 出口：对应路径的值）
int xmlENGetPathCount(char *,int ,char *);//返回xml指定的路径节点的字符串值（入口：xml报文，报文长度，xml路径 ）返回节点返回节点个数
int xmlENPathParseByIdx(char *,int ,char *,int ,char *);//返回xml指定的路径节点下标的字符串值（入口：xml报文，报文长度，xml路径，下标ID（0开始） 出口：对应路径的值）返回值的长度
int xmlPathGetCount(char *,int ,char *);//返回xml指定的路径节点的个数（入口：xml报文，报文长度，xml路径 ）返回节点的个数
int xmlPathGetIndexVal(char *,int ,char *,int ,char *);//返回xml指定的路径节点的个数（入口：xml报文，报文长度，xml路径,下标  出口：对应路径的值）返回值的长度

xmlDocPtr xmlInitDoc();//初始化一个xml的DOC
xmlNodePtr xmlInitRootNode(xmlDocPtr,char *,char *,char *);//初始化一个xml的根节点（入口：root名称，版本号，编码）返回root节点的指针
xmlNodePtr xmlAddItemNode(xmlDocPtr ,char *,char *);//向xml节点增加item和值（入口：上一级xmlNodePtr节点指针，节点，码值）返回新增对应节点的指针
int chkXmlNodeExists(xmlDocPtr,char *);//查询path是否存在,（入口：xmlNodePtr，key）存在返0,否则失败负数
//void xmlFreeDoc(xmlNodePtr *);//释放句柄（入口：根xmlNodePtr节点指针）

//for xml end

//for socekt start
int updSndClient(char *,char *,char *,int );//udp发送报文函数（入口：UDP服务器地址，UDP服务器端口，要发送的报文，报文长度）成功返回0，否则失败(点对点)
int updBrodSndClient(char *,char *,char *,int );//udp发送报文函数（入口：UDP服务器地址，UDP服务器端口，要发送的报文，报文长度）成功返回0，否则失败(点对点)
//for socket end

//for json start
int paraJsonGetObjType(char *,char *,int *);//解析json报文中指定key的类型（入口：json报文，key值 出口：key对应的类型）允许多层key值（key1.key2.key3）失败返回-1 成功返回0 类型有（0=json_type_null，1=json_type_boolean，2=json_type_double，3=json_type_int，4=json_type_object，5=json_type_array，6=json_type_string）
int paraJsonGetObjNum(char *,char *,int *);//获取json对象中指定key的键值对的数量（入口：json报文，key值 出口：key对象键值对的个数）返回该对象中键值对的数量，失败返回-1 成功返回0 
int paraJsonGetStrLen(char *,char *,int *);//解析json报文中指定字符串类型的key的value的长度（入口：json报文，key值(strings) 出口：key的值的长度）多层key值（key1.key2.key3）失败返回-1 成功返回0
int paraJsonGetStrVal(char *,char *,char *);//解析json报文中指定字符串类型的key的value的值（入口：json报文，key值(strings) 出口：value值 ）返回key值的长度，多层key值（key1.key2.key3）失败返回-1  成功返回长度
int paraJsonGetIntVal(char *,char *,int *);//解析json报文中指定int类型的key的value的值（入口：json报文，key值(strings) 出口：value值）返回key的值，多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetDubVal(char *,char *,double *);//解析json报文中指定double类型的key的value的长度（入口：json报文，key值(strings) 出口：value值）返回key的值，多层key值（key1.key2.key3）失败返回-1 ,成功返回0
int paraJsonGetBoolVal(char *,char *,bool *);//解析json报文中指定double类型的key的value的长度（入口：json报文，key值(strings) 出口：value值）返回key的值，多层key值（key1.key2.key3）失败返回-1 ,成功返回0
int paraJsonGetArrNum(char *,char *,int *);//解析json报文中指定array类型的key的value数组成员个数（入口：json报文，key值(array) 出口：array数成员个数）返回key值的长度，多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxType(char *,char *,int ,int *);//解析json报文中指定array类型的key的value数组对应下标的类型（入口：json报文，key值(array),array下标(0开始) 出口：对应下标值的类型）返回key值的长度，多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxLen(char *,char *,int ,int *);//解析json报文中指定array类型的key的value数组对应下标的string对应的长度（入口：json报文，key值(strings)，array下标(0开始) 出口：对应下标值的长度）(主要根据类型判断，比如array时表示成员个数，string时表示字符串的长度)返回key值的长度，多层key值（key1.key2.key3）失败返回-1,成功返回0 针对的是array类型是string的
int paraJsonGetArrIdxIntVal(char *,char *,int ,int *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始) 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxBoolVal(char *,char *,int ,bool *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始) 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxDubVal(char *,char *,int ,double *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始) 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxStrVal(char *,char *,int ,char *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始) 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0

int paraJsonGetArrIdxKeyType(char *,char *,int ,char *,int *);//解析json报文中指定array类型的key的value数组对应下标的类型（入口：json报文，key值(array),array下标(0开始),array中的key值 出口：对应下标值的类型）返回key对应值的类型，多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxKeyLen(char *,char *,int ,char *,int *);//解析json报文中指定array类型的key的value数组对应下标的string对应的长度（入口：json报文，key值(strings)，array下标(0开始),array中的key值 出口：对应下标值的string类型的长度）返回key值的长度(主要根据类型判断，比如array时表示成员个数，string时表示字符串的长度)，多层key值（key1.key2.key3）失败返回-1,成功返回0 针对的是array类型是string的
int paraJsonGetArrIdxKeyIntVal(char *,char *,int ,char *,int *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始),array中的key值 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxKeyBoolVal(char *,char *,int ,char *,bool *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始),array中的key值 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxKeyDubVal(char *,char *,int ,char *,double *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始),array中的key值 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0
int paraJsonGetArrIdxKeyStrVal(char *,char *,int ,char *,char *);//解析json报文中指定字符串类型的key的value的为sttring的值（入口：json报文，key值(strings),array下标(0开始),array中的key值 出口：对应下标string值），多层key值（key1.key2.key3）失败返回-1,成功返回0

json_object *addJsonInitNewObj(void);//初始化json对象上下文（出口：返回json_object指针）
void addJsonInitNewArry(json_object *);//初始化json arry对象上下文（出口：返回json_object指针）
int addJsonObjInt(json_object *,char *,int);//向json对象中新增int对象（入口：json_object指针 ，路径 ，int值）成功返回 0，否则-1
int addJsonObjInt64(json_object *,char *,long);//向json对象中新增int64对象（入口：json_object指针 ，路径 ，int64值）成功返回 0，否则-1
int addJsonObjDouble(json_object *,char *,double);//向json对象中新增double对象（入口：json_object指针 ，路径 ，double值）成功返回 0，否则-1
int addJsonObjBool(json_object *,char *,bool);//向json对象中新增bool对象（入口：json_object指针 ，路径 ，bool值）成功返回 0，否则-1
int addJsonObjStr(json_object *,char *,char *);//向json对象中新增string对象（入口：json_object指针 ，路径 ，string值）成功返回 0，否则-1
int chkJsonObjExist(json_object *,char *,json_object **);//检索json中对象是否已存在（入口：json_object指针 ，key 出口：key对应的json_object指针）存在返回1，不存在返回0
int getJsonObj(json_object *,char *,json_object **);//检索json中对象是否已存在（入口：json_object指针 ，key(多级key(aaa.bbb.ccc这样)) 出口：key对应的json_object指针）存在返回1，不存在返回0
void addJsonArryToObj(json_object *obj,char *key);//生成arry对象并将该对象添加到指定的对象下（入口：上级对象，arry对象的key值）
void addJsonObjToArry(json_object *arry,json_object *obj);//将obj对象添加到指定的arry对象里（入口：obj对象，arry对象）
void addonjsFreeObj(json_object *);//释放json对象上下文（入口：json_object指针）

//for json end
//for asterix cat021 start for 0.26
//生成一条 CAT021 v2.6 完整数据块（CAT+LEN+FSPEC+数据项），可用 zcsddl asterix_frame 直接解码
//入口：lng/lat 经度/纬度（度），hdg 磁航向（度），spd_kt 地速（节），fl 飞行高度层，icao 24位地址
//      cs 呼号（≤8字符），sq Mode-3/A 位打包值，trk 轨迹号，t128 当日UTC时间（1/128秒，24位）
//出口：out 数据块缓冲（≥128字节），返回数据块总字节数，失败返回-1
int pubGenCat021(double lng,double lat,double hdg,int spd_kt,int fl,unsigned int icao,char *cs,int sq,int trk,unsigned int t128,unsigned char *out);
int chkAstxCat(int16_t ,uint8_t *,int8_t);//校验asterix报文中的类型（入口：报文长度，报文(cat+len+body)，报文类型）成功返回0，失败返回-1
int chkAstxLen(int16_t ,uint8_t *);//校验asterix报文长度（入口：报文长度，报文(cat+len+body)）成功返回0，失败返回-1
int getAstx_021_010_sac(t_Adsb);//从t_Adsb结构体中取出021_010_sac(入口：t_Adsb结构体)，成功返回sac值（国家地区代码），失败返回-1
int getAstx_021_010_sic(t_Adsb);//从t_Adsb结构体中取出021_010_sic(入口：t_Adsb结构体)，成功返回sic值（系统设备ID），失败返回-1
int getAstx_021_020_ecat(t_Adsb);//从t_Adsb结构体中取出021_020_ecat(入口：t_Adsb结构体)，成功返回ecat值，失败返回-1
int getAstx_021_030_dettime(t_Adsb,char *);//从t_Adsb结构体中取出021_030_dettime(测量时间)(入口：t_Adsb结构体 出口：报文原始时间（hh:mm:ss.sss）)，成功返回0，失败返回-1
int getAstx_021_040_dcr(t_Adsb);//从t_Adsb结构体中取出021_040_dcr(入口：t_Adsb结构体)，成功返回dcr值（差分修正，0：无修正 1：修正），失败返回-1
int getAstx_021_040_gbs(t_Adsb);//从t_Adsb结构体中取出021_040_gbs(入口：t_Adsb结构体)，成功返回gbs值（0：Ground Bit not set 1：Ground Bit set），失败返回-1
int getAstx_021_040_sim(t_Adsb);//从t_Adsb结构体中取出021_040_sim(入口：t_Adsb结构体)，成功返回sim值（0：Actual target report 1：Simulated target report），失败返回-1
int getAstx_021_040_tst(t_Adsb);//从t_Adsb结构体中取出021_040_tst(入口：t_Adsb结构体)，成功返回tst值（0：Default 1：Test Target），失败返回-1
int getAstx_021_040_rab(t_Adsb);//从t_Adsb结构体中取出021_040_rab(入口：t_Adsb结构体)，成功返回rab值（0：Report from target transponder 1：Report from field monitor），失败返回-1
int getAstx_021_040_saa(t_Adsb);//从t_Adsb结构体中取出021_040_saa(入口：t_Adsb结构体)，成功返回saa值（0：Equipement not capable to provide Selected Altitude 1 Equipement capable to provide Selected Altitude），失败返回-1
int getAstx_021_040_spi(t_Adsb);//从t_Adsb结构体中取出021_040_spi(入口：t_Adsb结构体)，成功返回spi值（0：Absence of SPI 1：Special Position Identification），失败返回-1
int getAstx_021_040_atp(t_Adsb);//从t_Adsb结构体中取出021_040_atp(入口：t_Adsb结构体)，成功返回atp值（0: Non unique address 1: 24-Bit ICAO address 2: Surface vehicle address 3: Anonymous address 4-7: Reserved for future use），失败返回-1
int getAstx_021_040_arc(t_Adsb);//从t_Adsb结构体中取出021_040_arc(入口：t_Adsb结构体)，成功返回arc值（0: Unknown 1: 25 ft  2: 100 ft ），失败返回-1
int getAstx_021_070_m3a(t_Adsb);//从t_Adsb结构体中取出021_070_m3a(入口：t_Adsb结构体)，成功返回m3a值（所有16位的短整型，具体要哪一位，需要再二次处理），失败返回-1
int getAstx_021_080_ta(t_Adsb,char *);//从t_Adsb结构体中取出021_080_ta(入口：t_Adsb结构体 出口：Target Address（16进制字符串）最大6位长)，成功返回ta值（Target Address，返回是整型，但是需要转成6位十六进制字符），失败返回-1
int getAstx_021_090_pa(t_Adsb);//从t_Adsb结构体中取出021_090_pa(入口：t_Adsb结构体)，成功返回pa值（Position Accuracy）（0：未知或> 10NM（NM=海里） 1：≤ 10NM   2：≤ 4NM    3：≤ 2NM    4：≤ 1NM    5：≤ 0.5NM  6：≤ 0.25NM 7：≤ 92.6m  8：≤ 30m    9：≤ 3m ），失败返回-1
int getAstx_021_095_va(t_Adsb);//从t_Adsb结构体中取出021_095_va(入口：t_Adsb结构体)，成功返回va值（Velocity Accuracy）（0 ≥ 10m/s 或未知;1 < 10m/s;2 < 3m/s;3 < 1m/s;4 < 0.3m/s），失败返回-1
//int getAstx_021_110_va(t_Adsb);//从t_Adsb结构体中取出021_095_va(入口：t_Adsb结构体)，成功返回va值，失败返回-1
int getAstx_021_130_lat(t_Adsb,double *);//从t_Adsb结构体中取出021_130_lat(入口：t_Adsb结构体 出口：lat值(不需要转换的纬度值))，成功返回0，失败返回-1
int getAstx_021_130_lon(t_Adsb,double *);//从t_Adsb结构体中取出021_130_lon(入口：t_Adsb结构体 出口：lon值(不需要转换的经度值))，成功返回0，失败返回-1
int getAstx_021_131_mam(t_Adsb);//从t_Adsb结构体中取出021_131_mam(入口：t_Adsb结构体)，成功返回mam值（信号强度 单位dBm，区间0-255），失败返回-1
int getAstx_021_140_alt(t_Adsb,double *);//从t_Adsb结构体中取出021_140_alt(入口：t_Adsb结构体 出口：alt值)（geom_altitude，单位：米），成功返回0，失败返回-1
int getAstx_021_145_fl(t_Adsb,double *);//从t_Adsb结构体中取出021_145_fl(入口：t_Adsb结构体 出口：fl值(Flight Level，单位：米，代表大气压高))，成功返回0，失败返回-1
int getAstx_021_146_sas(t_Adsb);//从t_Adsb结构体中取出021_146_sas(入口：t_Adsb结构体)，成功返回sas值(selected altitude的源 0: No source information provided 1: Source Information provided	)，失败返回-1
int getAstx_021_146_src(t_Adsb);//从t_Adsb结构体中取出021_146_src(入口：t_Adsb结构体)，成功返回src值（selected altitude的源 00: Unknown 01: Aircraft Altitude 10: FCU/MSP Selected Altitude 11: FMS Selected Altitude），失败返回-1
int getAstx_021_146_alt(t_Adsb,double *);//从t_Adsb结构体中取出021_146_alt(入口：t_Adsb结构体 出口：alt值)(selected altitude 单位：米)，成功返回0，失败返回-1
int getAstx_021_148_mv(t_Adsb);//从t_Adsb结构体中取出021_148_mv(入口：t_Adsb结构体)，成功返回mv值（Manage Vertical Mode 0: Not active 1: Active），失败返回-1
int getAstx_021_148_ah(t_Adsb);//从t_Adsb结构体中取出021_148_ah(入口：t_Adsb结构体)，成功返回ah值（Altitude Hold Mode 0: Not active 1: Active），失败返回-1
int getAstx_021_148_am(t_Adsb);//从t_Adsb结构体中取出021_148_am(入口：t_Adsb结构体)，成功返回am值（Approach Mode 0: Not active 1: Active），失败返回-1
int getAstx_021_148_alt(t_Adsb,double *);//从t_Adsb结构体中取出021_148_alt(入口：t_Adsb结构体 出口：alt值)（Final State Selected Altitude 单位：米），成功返回0，失败返回-1
int getAstx_021_150_im(t_Adsb);//从t_Adsb结构体中取出021_150_im(入口：t_Adsb结构体)，成功返回im值（Air Speed Type 0:IAS 1:Mach），失败返回-1
int getAstx_021_150_spd(t_Adsb,double *);//从t_Adsb结构体中取出021_150_spd(入口：t_Adsb结构体 出口：spd值)(Air Speed 当Air Speed Type为0时，单位为海里，1时单位为马赫)，成功返回0，失败返回-1
int getAstx_021_151_spd(t_Adsb,double *);//从t_Adsb结构体中取出021_151_spd(入口：t_Adsb结构体 出口：spd值)（True Airspeed，单位：米/秒），成功返回0，失败返回-1
int getAstx_021_152_mag(t_Adsb,double *);//从t_Adsb结构体中取出021_152_mag(入口：t_Adsb结构体 出口：mag值)（Magnetic Heading（磁航向） 单位：度），成功返回0，失败返回-1
int getAstx_021_155_bvr(t_Adsb);//从t_Adsb结构体中取出021_155_bvr(入口：t_Adsb结构体)，成功返回bvr值（Barometric Vertical Rate（气压式垂直速度） 单位：米/秒），失败返回-1
int getAstx_021_157_gvr(t_Adsb,double *);//从t_Adsb结构体中取出021_157_gvr(入口：t_Adsb结构体 出口：gvr值)（Geometric Vertical Rate（几何垂直速度） 单位：米/秒），成功返回0，失败返回-1
int getAstx_021_160_spd(t_Adsb,double *);//从t_Adsb结构体中取出021_160_spd(入口：t_Adsb结构体 出口：spd值)（Ground Speed（地速） 单位：米/秒），成功返回0，失败返回-1
int getAstx_021_160_ta(t_Adsb,double *);//从t_Adsb结构体中取出021_160_ta(入口：t_Adsb结构体 出口：ta值)（Track Angle（航迹角） 单位：度），成功返回0，失败返回-1
int getAstx_021_165_rate(t_Adsb,double *);//从t_Adsb结构体中取出021_165_rate(入口：t_Adsb结构体 出口：rate值)（Rate Of Turn（转弯率） 度/秒），成功返回0，失败返回-1
int getAstx_021_170_targid(t_Adsb,char *);//从t_Adsb结构体中取出021_170_targid(入口：t_Adsb结构体 出口：targid值)（aircraft identification（飞行器标识） 最大8个字符长度），成功返回0，失败返回-1
int getAstx_021_200_sta(t_Adsb);//从t_Adsb结构体中取出021_200_sta(入口：t_Adsb结构体)，成功返回sta值（Target Status（飞行器状态） 0: No emergency / not reported 1: General emergency 2: Lifeguard / medical 3: Minimum fuel 4: No communications 5: Unlawful interference），失败返回-1
int getAstx_021_210_lti(t_Adsb);//从t_Adsb结构体中取出021_210_lti(入口：t_Adsb结构体)，成功返回lti值（Link Technology Indicator（链路技术标志）所有五个参数标志位的int型值，包括（TI、MDS、UAT、VDL、OTR）这些标志，这些值都是boolean型，需要用的话要拆分），失败返回-1 
int getAstx_021_220_ws(t_Adsb,double *);//从t_Adsb结构体中取出021_220_ws(入口：t_Adsb结构体 出口：ws值)（Met Information（气象信息中的风速） 单位：米/秒），成功返回0，失败返回-1 
int getAstx_021_220_wd(t_Adsb,double *);//从t_Adsb结构体中取出021_220_wd(入口：t_Adsb结构体 出口：wd值)（Met Information（气象信息中的风向） 单位：度），成功返回0，失败返回-1 
int getAstx_021_220_tmp(t_Adsb,double *);//从t_Adsb结构体中取出021_220_tmp(入口：t_Adsb结构体 出口：tmp值)（Met Information（气象信息中的温度） 单位：摄氏度），成功返回0，失败返回-1 
int getAstx_021_220_trb(t_Adsb);//从t_Adsb结构体中取出021_220_trb(入口：t_Adsb结构体)，成功返回trb值（Met Information（气象信息中的湍流） 0-15之间代表湍流强度），失败返回-1 
int getAstx_021_230_ra(t_Adsb,double *);//从t_Adsb结构体中取出021_230_ra(入口：t_Adsb结构体 出口：ra值)（Roll Angle（翻滚角） 单位：度），成功返回0，失败返回-1 
//for asterix cat021 end for v0.26
//for asterix cat048 start for v1.17
int getAstx_048_010_sac(t_Rtgt);//从t_Rtgt结构体中取出048_010_sac(入口：t_Rtgt结构体) 成功返回sac,失败返回-1
int getAstx_048_010_sic(t_Rtgt);//从t_Rtgt结构体中取出048_010_sic(入口：t_Rtgt结构体) 成功返回sic,失败返回-1
int getAstx_048_020_psr(t_Rtgt);//从t_Rtgt结构体中取出048_020_psr(入口：t_Rtgt结构体) 成功返回psr标志,失败返回-1
int getAstx_048_020_ssr(t_Rtgt);//从t_Rtgt结构体中取出048_020_ssr(入口：t_Rtgt结构体) 成功返回ssr标志,失败返回-1
int getAstx_048_020_mdsa(t_Rtgt);//从t_Rtgt结构体中取出048_020_mdsa(入口：t_Rtgt结构体) 成功返回Single ModeS All-Call标志,失败返回-1
int getAstx_048_020_mdsr(t_Rtgt);//从t_Rtgt结构体中取出048_020_mdsr(入口：t_Rtgt结构体) 成功返回Single ModeS Roll-Call标志,失败返回-1
int getAstx_048_020_sim(t_Rtgt);//从t_Rtgt结构体中取出048_020_sim(入口：t_Rtgt结构体) 成功返回SIM(0:Actual target report 1:Simulated target report),失败返回-1
int getAstx_048_020_rdp(t_Rtgt);//从t_Rtgt结构体中取出048_020_rdp(入口：t_Rtgt结构体) 成功返回RDP值（0：Report from RDP Chain 1  1：Report from RDP Chain 2）,失败返回-1
int getAstx_048_020_spi(t_Rtgt);//从t_Rtgt结构体中取出048_020_spi(入口：t_Rtgt结构体) 成功返回SPI（0：Absence of SPI 1:Special Position Identification）,失败返回-1
int getAstx_048_020_rab(t_Rtgt);//从t_Rtgt结构体中取出048_020_rab(入口：t_Rtgt结构体) 成功返回RAB（0:Report from aircraft transponder 1:Report from field monitor）,失败返回-1
int getAstx_048_020_tst(t_Rtgt);//从t_Rtgt结构体中取出048_020_tst(入口：t_Rtgt结构体) 成功返回tst(0:Real target report 1:Test target report),失败返回-1
int getAstx_048_020_me(t_Rtgt);//从t_Rtgt结构体中取出048_020_me(入口：t_Rtgt结构体) 成功返回ME(0:No military emergency 1:Military emergency),失败返回-1
int getAstx_048_020_mi(t_Rtgt);//从t_Rtgt结构体中取出048_020_mi(入口：t_Rtgt结构体) 成功返回MI(0:No military identification 1:Military identification),失败返回-1
int getAstx_048_020_fri(t_Rtgt);//从t_Rtgt结构体中取出048_020_fri(入口：t_Rtgt结构体) 成功返回fri(00:No Mode 4 interrogation 01:Friendly target 10:Unknown target 11:No reply),失败返回-1
int getAstx_048_030_wec(t_Rtgt,int **);//从t_Rtgt结构体中取出048_030_wec(入口：t_Rtgt结构体 出口：int数组（最大20个成员）) 成功返回Warning/Error Code(0-20的错误码或警告码)的个数,失败返回-1
int getAstx_048_040_rho(t_Rtgt,double *);//从t_Rtgt结构体中取出048_040_rho(入口：t_Rtgt结构体 出口：double) 成功返回RHO（单位：meters）,失败返回-1
int getAstx_048_040_theta(t_Rtgt,double *);//从t_Rtgt结构体中取出048_040_theta(入口：t_Rtgt结构体 出口：double) 成功返回THETA(单位：度),失败返回-1
int getAstx_048_042_xcomp(t_Rtgt,double *);//从t_Rtgt结构体中取出048_042_xcomp(入口：t_Rtgt结构体 出口：double) 成功返回X-Component（单位：meters）,失败返回-1
int getAstx_048_042_ycomp(t_Rtgt,double *);//从t_Rtgt结构体中取出048_042_ycomp(入口：t_Rtgt结构体 出口：double) 成功返回Y-Component（单位：meters）,失败返回-1
int getAstx_048_050_v(t_Rtgt);//从t_Rtgt结构体中取出048_050_v(入口：t_Rtgt结构体) 成功返回V(0:Code validated 1:Code not validated),失败返回-1
int getAstx_048_050_g(t_Rtgt);//从t_Rtgt结构体中取出048_050_g(入口：t_Rtgt结构体) 成功返回G(0:Default 1:Garbled code),失败返回-1
int getAstx_048_050_l(t_Rtgt);//从t_Rtgt结构体中取出048_050_l(入口：t_Rtgt结构体) 成功返回L(0:Mode-2 code as derived from the reply of the transponder 1:Smoothed Mode-2 code as provided by a local tracker),失败返回-1
int getAstx_048_050_m2c(t_Rtgt);//从t_Rtgt结构体中取出048_050_m2c(入口：t_Rtgt结构体) 成功返回Mode-2 code in octal representation,失败返回-1
int getAstx_048_055_v(t_Rtgt);//从t_Rtgt结构体中取出048_055_v(入口：t_Rtgt结构体) 成功返回V(0:Code validated 1:Code not validated),失败返回-1
int getAstx_048_055_g(t_Rtgt);//从t_Rtgt结构体中取出048_055_g(入口：t_Rtgt结构体) 成功返回G(0:Default 1:Garbled code),失败返回-1
int getAstx_048_055_l(t_Rtgt);//从t_Rtgt结构体中取出048_055_l(入口：t_Rtgt结构体) 成功返回L(0:Mode-1 code as derived from the reply of the transponder 1:Smoothed Mode-1 code as provided by a local tracker),失败返回-1
int getAstx_048_055_m1c(t_Rtgt);//从t_Rtgt结构体中取出048_055_m1c(入口：t_Rtgt结构体) 成功返回Mode-1 code,失败返回-1
int getAstx_048_060_m2cc(t_Rtgt);//从t_Rtgt结构体中取出048_060_m2cc(入口：t_Rtgt结构体) 成功返回Mode-2 Code Confidence Indicator(0:High quality pulse Xi 1:Low quality pulse Xi),失败返回-1
int getAstx_048_065_m1cc(t_Rtgt);//从t_Rtgt结构体中取出048_065_m1cc(入口：t_Rtgt结构体) 成功返回Mode-1 Code Confidence Indicator(0:High quality pulse Xi 1:Low quality pulse Xi),失败返回-1
int getAstx_048_070_v(t_Rtgt);//从t_Rtgt结构体中取出048_070_v(入口：t_Rtgt结构体) 成功返回V(0:Code validated 1:Code not validated),失败返回-1
int getAstx_048_070_g(t_Rtgt);//从t_Rtgt结构体中取出048_070_g(入口：t_Rtgt结构体) 成功返回G(0:Default 1:Garbled code),失败返回-1
int getAstx_048_070_l(t_Rtgt);//从t_Rtgt结构体中取出048_070_l(入口：t_Rtgt结构体) 成功返回L(0:Mode-3/A code derived from the reply of the transponder 1:Mode-3/A code not extracted during the last scan),失败返回-1
int getAstx_048_070_m3rr(t_Rtgt,char *);//从t_Rtgt结构体中取出048_070_m3rr(入口：t_Rtgt结构体 出口：Mode-3/A reply in octal representation（4位8进制的串）) 成功返回0,失败返回-1
int getAstx_048_080_m3cc(t_Rtgt);//从t_Rtgt结构体中取出048_080_m3cc(入口：t_Rtgt结构体) 成功返回Mode-3/A Code Confidence Indicator(0:High quality pulse Xi 1:Low quality pulse Xi),失败返回-1
int getAstx_048_090_v(t_Rtgt);//从t_Rtgt结构体中取出048_090_v(入口：t_Rtgt结构体) 成功返回V(0:Code validated 1:Code not validated),失败返回-1
int getAstx_048_090_g(t_Rtgt);//从t_Rtgt结构体中取出048_090_g(入口：t_Rtgt结构体) 成功返回G(0:Default 1:Garbled code),失败返回-1
int getAstx_048_090_fl(t_Rtgt,double *);//从t_Rtgt结构体中取出048_090_fl(入口：t_Rtgt结构体 出口：Flight Level（浮点型）) 成功返回Flight Level(单位：meters),失败返回-1
int getAstx_048_100_v(t_Rtgt);//从t_Rtgt结构体中取出048_100_v(入口：t_Rtgt结构体) 成功返回V(0:Code validated 1:Code not validated),失败返回-1
int getAstx_048_100_g(t_Rtgt);//从t_Rtgt结构体中取出048_100_g(入口：t_Rtgt结构体) 成功返回G(0:Default 1:Garbled code),失败返回-1
int getAstx_048_100_mcg(t_Rtgt);//从t_Rtgt结构体中取出048_100_mcg(入口：t_Rtgt结构体) 成功返回Mode-C reply in Gray notation,失败返回-1
int getAstx_048_100_qxi(t_Rtgt);//从t_Rtgt结构体中取出048_100_qxi(入口：t_Rtgt结构体) 成功返回QXi(0:High quality pulse Xi 1:Low quality pulse Xi),失败返回-1
int getAstx_048_110_hgt(t_Rtgt,double *);//从t_Rtgt结构体中取出048_110_hgt(入口：t_Rtgt结构体 出口：3D height（浮点型）) 成功返回Height Measured by a 3D Radar(单位：meters),失败返回-1
int getAstx_048_120_cal(t_Rtgt,double *);//从t_Rtgt结构体中取出048_120_cal(入口：t_Rtgt结构体 出口：Calculated Doppler Speed（浮点型）) 成功返回CAL(Calculated Doppler Speed,coded in two’s complement 单位：meters/sec),失败返回-1
int getAstx_048_120_dop(t_Rtgt,double *);//从t_Rtgt结构体中取出048_120_dop(入口：t_Rtgt结构体 出口：Doppler Speed（浮点型）) 成功返回DOP(Doppler Speed 单位：meters/sec),失败返回-1
int getAstx_048_120_amb(t_Rtgt,double *);//从t_Rtgt结构体中取出048_120_amb(入口：t_Rtgt结构体 出口：Ambiguity Range（浮点型）) 成功返回Ambiguity Range(单位：meters/sec),失败返回-1
int getAstx_048_120_frq(t_Rtgt);//从t_Rtgt结构体中取出048_120_frq(入口：t_Rtgt结构体) 成功返回Transmitter Frequency(单位：Mhz),失败返回-1
int getAstx_048_130_srl(t_Rtgt,double *);//从t_Rtgt结构体中取出048_130_srl(入口：t_Rtgt结构体 出口：SSR plot runlength(浮点型)) 成功返回SRL（SSR plot runlength, expressed as a positive binary value）（单位：度）,失败返回-1
int getAstx_048_130_srr(t_Rtgt);//从t_Rtgt结构体中取出048_130_srr(入口：t_Rtgt结构体) 成功返回Number of received replies for (M)SSR,失败返回-1
int getAstx_048_130_sam(t_Rtgt);//从t_Rtgt结构体中取出048_130_sam(入口：t_Rtgt结构体) 成功返回Amplitude of (M)SSR reply （单位：dBm）,失败返回-1
int getAstx_048_130_prl(t_Rtgt,double *);//从t_Rtgt结构体中取出048_130_prl(入口：t_Rtgt结构体 出口：Primary Plot Runlength（浮点型）) 成功返回（Primary Plot Runlength,expressed as positive binary value）（单位：度）,失败返回-1
int getAstx_048_130_pam(t_Rtgt);//从t_Rtgt结构体中取出048_130_pam(入口：t_Rtgt结构体) 成功返回Amplitude of Primary Plot（单位：dBm）,失败返回-1
int getAstx_048_130_rpd(t_Rtgt,double *);//从t_Rtgt结构体中取出048_130_rpd(入口：t_Rtgt结构体 出口：Range (PSR-SSR)（浮点型）) 成功返回Range (PSR-SSR)（单位：meters）,失败返回-1
int getAstx_048_130_apd(t_Rtgt,double *);//从t_Rtgt结构体中取出048_130_apd(入口：t_Rtgt结构体 出口：Azimuth (PSR-SSR)（浮点型）) 成功返回Azimuth (PSR-SSR)（单位：度）,失败返回-1
int getAstx_048_140_tod(t_Rtgt,char *);//从t_Rtgt结构体中取出048_140_tod(入口：t_Rtgt结构体 出口：Time of Day（hh:mm:ss.sss）) 成功返回0,失败返回-1
int getAstx_048_161_trackno(t_Rtgt);//从t_Rtgt结构体中取出048_161_trackno(入口：t_Rtgt结构体) 成功返回Track Number,失败返回-1
int getAstx_048_170_trkst_cnf(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_cnf(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) CNF,失败返回-1
int getAstx_048_170_trkst_rad(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_rad(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) RAD,失败返回-1
int getAstx_048_170_trkst_dou(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_dou(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) DOU,失败返回-1
int getAstx_048_170_trkst_mah(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_mah(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) MAH,失败返回-1
int getAstx_048_170_trkst_cdm(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_cdm(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) CDM,失败返回-1
int getAstx_048_170_trkst_tre(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_tre(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) TRE,失败返回-1
int getAstx_048_170_trkst_gho(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_gho(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) GHO,失败返回-1
int getAstx_048_170_trkst_sup(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_sup(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) SUP,失败返回-1
int getAstx_048_170_trkst_tcc(t_Rtgt);//从t_Rtgt结构体中取出048_170_trkst_tcc(入口：t_Rtgt结构体) 成功返回Status of monoradar track (PSR and/or SSR updated) TCC,失败返回-1
int getAstx_048_200_spd(t_Rtgt,double *);//从t_Rtgt结构体中取出048_200_spd(入口：t_Rtgt结构体 出口：calculated groundspeed（浮点型）) 成功返回calculated groundspeed（单位：meters/second）,失败返回-1
int getAstx_048_200_hdg(t_Rtgt,double *);//从t_Rtgt结构体中取出048_200_hdg(入口：t_Rtgt结构体 出口：calculated heading（浮点型）) 成功返回calculated heading(单位：度),失败返回-1
int getAstx_048_210_x(t_Rtgt,double *);//从t_Rtgt结构体中取出048_210_x(入口：t_Rtgt结构体 出口：Sigma (X)) 成功返回0（Standard Deviation on the horizontal axis of the local grid system）（单位：meters）,失败返回-1
int getAstx_048_210_y(t_Rtgt,double *);//从t_Rtgt结构体中取出048_210_y(入口：t_Rtgt结构体 出口：Sigma (Y)) 成功返回0（Standard Deviation on the vertical axis of the local grid system）（单位：meters）,失败返回-1
int getAstx_048_210_v(t_Rtgt,double *);//从t_Rtgt结构体中取出048_210_v(入口：t_Rtgt结构体 出口：Sigma (V)) 成功返回0（Standard Deviation on the groundspeed within the local grid system）（单位：meters）,失败返回-1
int getAstx_048_210_h(t_Rtgt,double *);//从t_Rtgt结构体中取出048_210_h(入口：t_Rtgt结构体 出口：Sigma (H)) 成功返回0（Standard Deviation on the heading within the local grid system）（单位：度）,失败返回-1
int getAstx_048_220_airaddr(t_Rtgt,char *);//从t_Rtgt结构体中取出048_220_airaddr(入口：t_Rtgt结构体 出口：3位16进制字符串) 成功返回0,失败返回-1
int getAstx_048_230_com(t_Rtgt);//从t_Rtgt结构体中取出048_230_com(入口：t_Rtgt结构体) 成功返回Communications capability of the transponder（0-7）,失败返回-1
int getAstx_048_230_stat(t_Rtgt);//从t_Rtgt结构体中取出048_230_stat(入口：t_Rtgt结构体) 成功返回Flight Status（0-7）,失败返回-1
int getAstx_048_230_si(t_Rtgt);//从t_Rtgt结构体中取出048_230_si(入口：t_Rtgt结构体) 成功返回SI/II Transponder Capability（0:SI-Code Capable 1:II-Code Capable）,失败返回-1
int getAstx_048_230_mssc(t_Rtgt);//从t_Rtgt结构体中取出048_230_mssc(入口：t_Rtgt结构体) 成功返回Mode-S Specific Service Capability（0：No 1：Yes）,失败返回-1
int getAstx_048_230_arc(t_Rtgt);//从t_Rtgt结构体中取出048_230_arc(入口：t_Rtgt结构体) 成功返回Altitude reporting capability（0：100 ft resolution 1：25 ft resolution）,失败返回-1
int getAstx_048_230_aic(t_Rtgt);//从t_Rtgt结构体中取出048_230_aic(入口：t_Rtgt结构体) 成功返回Aircraft identification capability（0：No 1：Yes）,失败返回-1
int getAstx_048_230_ba(t_Rtgt);//从t_Rtgt结构体中取出048_230_ba(入口：t_Rtgt结构体) 成功返回BDS 1,0 bit 16,失败返回-1
int getAstx_048_230_bb(t_Rtgt);//从t_Rtgt结构体中取出048_230_bb(入口：t_Rtgt结构体) 成功返回BDS 1,0 bits 37/40,失败返回-1
int getAstx_048_240_airid(t_Rtgt,char *);//从t_Rtgt结构体中取出048_240_airid(入口：t_Rtgt结构体 出口：Aircraft Identification（最大8位长）) 成功返回0 Aircraft Identification（8位字符串）,失败返回-1
//int getAstx_048_250_msb(t_Rtgt);//从t_Rtgt结构体中取出048_250_msb(入口：t_Rtgt结构体) 成功返回xxx,失败返回-1
//int getAstx_048_250_mb(t_Rtgt);//从t_Rtgt结构体中取出048_250_mb(入口：t_Rtgt结构体) 成功返回xxx,失败返回-1
//int getAstx_048_250_data(t_Rtgt);//从t_Rtgt结构体中取出048_250_data(入口：t_Rtgt结构体) 成功返回xxx,失败返回-1
//int getAstx_048_250_bds1(t_Rtgt);//从t_Rtgt结构体中取出048_250_bds1(入口：t_Rtgt结构体) 成功返回xxx,失败返回-1
//int getAstx_048_250_bds2(t_Rtgt);//从t_Rtgt结构体中取出048_250_bds2(入口：t_Rtgt结构体) 成功返回xxx,失败返回-1
//int getAstx_048_260_acas(t_Rtgt);//从t_Rtgt结构体中取出048_260_acas(入口：t_Rtgt结构体) 成功返回ACAS Resolution Advisory Report（Seven-octet fixed length Data Item）,失败返回-1
//for asterix cat048 end for v1.17
//for asterix cat062 start for v1.17
int getAstx_062_010_sac(t_Strk);//从t_Rtgt结构体中取出062_010_sac(入口：t_Rtgt结构体) 成功返回System Area Code,失败返回-1
int getAstx_062_010_sic(t_Strk);//从t_Rtgt结构体中取出062_010_sic(入口：t_Rtgt结构体) 成功返回System Identification Code,失败返回-1
int getAstx_062_015_svrid(t_Strk);//从t_Rtgt结构体中取出062_015_svrid(入口：t_Rtgt结构体) 成功返回Service Identification,失败返回-1
int getAstx_062_040_trackno(t_Strk);//从t_Rtgt结构体中取出062_040_trackno(入口：t_Rtgt结构体) 成功返回Track Number,失败返回-1
int getAstx_062_060_tmc(t_Strk);//从t_Rtgt结构体中取出062_060_tmc(入口：t_Rtgt结构体) 成功返回Track Mode 3/A Code,失败返回-1
int getAstx_062_070_tod(t_Strk,char *);//从t_Rtgt结构体中取出062_070_tod(入口：t_Rtgt结构体 出口：Time Of Track Information(hh:mm:ss.sss)) 成功返回Time Of Track Information,失败返回-1
int getAstx_062_080_trkst_mon(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_mon(入口：t_Rtgt结构体) 成功返回Multisensor track or Monosensor track(0:Multisensor track 1:Monosensor track),失败返回-1
int getAstx_062_080_trkst_spi(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_spi(入口：t_Rtgt结构体) 成功返回SPI present in the last report received from a sensor capable of decoding this data(0:default value 1:SPI present in the last report received from a sensor capable of decoding this data),失败返回-1
int getAstx_062_080_trkst_mrh(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_mrh(入口：t_Rtgt结构体) 成功返回Most Reliable Height(0:default value 1:SPI present in the last report received from a sensor capable of decoding this data)(0:Barometric altitude 1:Geometric altitude more reliable),失败返回-1
int getAstx_062_080_trkst_src(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_src(入口：t_Rtgt结构体) 成功返回Source of calculated track,失败返回-1
int getAstx_062_080_trkst_cnf(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_cnf(入口：t_Rtgt结构体) 成功返回Confirmed track(0:Confirmed track,1:Tentative track),失败返回-1
int getAstx_062_080_trkst_sim(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_sim(入口：t_Rtgt结构体) 成功返回Simulated track(0:Actual track,1:Simulated track),失败返回-1
int getAstx_062_080_trkst_tse(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_tse(入口：t_Rtgt结构体) 成功返回last message transmitted to the user for the track(0:default value,1:last message transmitted to the user for the track),失败返回-1
int getAstx_062_080_trkst_tsb(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_tsb(入口：t_Rtgt结构体) 成功返回first message transmitted to the user for the track(0:default value,1:first message transmitted to the user for the track),失败返回-1
int getAstx_062_080_trkst_fpc(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_fpc(入口：t_Rtgt结构体) 成功返回Flight plan correlated(0:Not flight-plan correlated,1:Flight plan correlated),失败返回-1
int getAstx_062_080_trkst_aff(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_aff(入口：t_Rtgt结构体) 成功返回ADS-B data inconsistent with other surveillance information(0:default value,1:ADS-B data inconsistent with other surveillance information),失败返回-1
int getAstx_062_080_trkst_stp(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_stp(入口：t_Rtgt结构体) 成功返回Slave Track Promotion(0:default value,1:Slave Track Promotion),失败返回-1
int getAstx_062_080_trkst_kos(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_kos(入口：t_Rtgt结构体) 成功返回Background service used(0:Complementary service used,1:Background service used),失败返回-1
int getAstx_062_080_trkst_ama(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_ama(入口：t_Rtgt结构体) 成功返回track resulting from amalgamation process(0:track not resulting from amalgamation process,1:track resulting from amalgamation process),失败返回-1
int getAstx_062_080_trkst_md4(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_md4(入口：t_Rtgt结构体) 成功返回Mode 4 interrogation,失败返回-1
int getAstx_062_080_trkst_me(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_me(入口：t_Rtgt结构体) 成功返回Military Emergency present in the last report received from a sensor capable of decoding this data(0:default value,1:Military Emergency present in the last report received from a sensor capable of decoding this data),失败返回-1
int getAstx_062_080_trkst_mi(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_mi(入口：t_Rtgt结构体) 成功返回Military Identification present in the last report received from a sensor capable of decoding this data(0:default value,1:Military Identification present in the last report received from a sensor capable of decoding this data),失败返回-1
int getAstx_062_080_trkst_md5(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_md5(入口：t_Rtgt结构体) 成功返回Mode 5 interrogation,失败返回-1
int getAstx_062_080_trkst_cst(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_cst(入口：t_Rtgt结构体) 成功返回coasting,失败返回-1
int getAstx_062_080_trkst_psr(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_psr(入口：t_Rtgt结构体) 成功返回Age of the last received PSR track,失败返回-1
int getAstx_062_080_trkst_ssr(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_ssr(入口：t_Rtgt结构体) 成功返回Age of the last received SSR track,失败返回-1
int getAstx_062_080_trkst_mds(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_mds(入口：t_Rtgt结构体) 成功返回Age of the last received Mode S track,失败返回-1
int getAstx_062_080_trkst_ads(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_ads(入口：t_Rtgt结构体) 成功返回Age of the last received ADS-B track,失败返回-1
int getAstx_062_080_trkst_suc(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_suc(入口：t_Rtgt结构体) 成功返回Special Used Code,失败返回-1
int getAstx_062_080_trkst_aac(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_aac(入口：t_Rtgt结构体) 成功返回Assigned Mode A Code Conflict,失败返回-1
int getAstx_062_080_trkst_sds(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_sds(入口：t_Rtgt结构体) 成功返回Surveillance Data Status,失败返回-1
int getAstx_062_080_trkst_ems(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_ems(入口：t_Rtgt结构体) 成功返回Emergency Status Indication,失败返回-1
int getAstx_062_080_trkst_pft(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_pft(入口：t_Rtgt结构体) 成功返回Potential False Track Indication,失败返回-1
int getAstx_062_080_trkst_fplt(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_fplt(入口：t_Rtgt结构体) 成功返回Track created / updated with FPL data,失败返回-1
int getAstx_062_080_trkst_dupt(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_dupt(入口：t_Rtgt结构体) 成功返回Duplicate Mode 3/A Code,失败返回-1
int getAstx_062_080_trkst_dupf(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_dupf(入口：t_Rtgt结构体) 成功返回Duplicate Flight Plan,失败返回-1
int getAstx_062_080_trkst_dupm(t_Strk);//从t_Rtgt结构体中取出062_080_trkst_dupm(入口：t_Rtgt结构体) 成功返回Duplicate Flight Plan due to manual,失败返回-1
int getAstx_062_100_cts_x(t_Strk,double *);//从t_Rtgt结构体中取出062_100_cts_x(入口：t_Rtgt结构体 出口：X坐标值（浮点型）) 成功返回0,失败返回-1 (Cartesian))
int getAstx_062_100_cts_y(t_Strk,double *);//从t_Rtgt结构体中取出062_100_cts_y(入口：t_Rtgt结构体 出口：Y坐标值（浮点型）) 成功返回0,失败返回-1 (Cartesian))
int getAstx_062_105_lat(t_Strk,double *);//从t_Rtgt结构体中取出062_105_lat(入口：t_Rtgt结构体 出口：Latitude值（浮点型）) 成功返回0,失败返回-1 (WGS.84))
int getAstx_062_105_lon(t_Strk,double *);//从t_Rtgt结构体中取出062_105_lon(入口：t_Rtgt结构体 出口：Longitude值（浮点型）) 成功返回0,失败返回-1 (WGS.84))
int getAstx_062_110_sum(t_Strk);//从t_Rtgt结构体中取出062_110_sum(入口：t_Rtgt结构体) 成功返回Mode 5 Summary,失败返回-1 
int getAstx_062_110_pin(t_Strk);//从t_Rtgt结构体中取出062_110_pin(入口：t_Rtgt结构体) 成功返回Mode 5 PIN Code,失败返回-1 
int getAstx_062_110_nat(t_Strk);//从t_Rtgt结构体中取出062_110_nat(入口：t_Rtgt结构体) 成功返回Mode 5 National Origin Code,失败返回-1 
int getAstx_062_110_mis(t_Strk);//从t_Rtgt结构体中取出062_110_mis(入口：t_Rtgt结构体) 成功返回Mode 5 Mission Code,失败返回-1 
int getAstx_062_110_lat(t_Strk,double *);//从t_Rtgt结构体中取出062_110_lat(入口：t_Rtgt结构体 出口：Latitude值（浮点型）) 成功返回Mode 5 Reported Position lat,失败返回-1 
int getAstx_062_110_lon(t_Strk,double *);//从t_Rtgt结构体中取出062_110_lon(入口：t_Rtgt结构体 出口：Longitude值（浮点型）) 成功返回Mode 5 Reported Position lon,失败返回-1 
int getAstx_062_110_ga(t_Strk,double *);//从t_Rtgt结构体中取出062_110_ga(入口：t_Rtgt结构体) 成功返回Mode 5 GNSS-derived Altitude(单位：meters),失败返回-1 
int getAstx_062_110_em1(t_Strk);//从t_Rtgt结构体中取出062_110_em1(入口：t_Rtgt结构体) 成功返回Extended Mode 1 Code in Octal Representation,失败返回-1 
int getAstx_062_110_tos(t_Strk);//从t_Rtgt结构体中取出062_110_tos(入口：t_Rtgt结构体) 成功返回Time Offset for POS and GA,失败返回-1 
int getAstx_062_110_xp(t_Strk);//从t_Rtgt结构体中取出062_110_xp(入口：t_Rtgt结构体) 成功返回X Pulse Presence,失败返回-1 
//int getAstx_062_110_m5(t_Strk);//从t_Rtgt结构体中取出062_110_m5(入口：t_Rtgt结构体) 成功返回Mode 5 interrogation,失败返回-1 
//int getAstx_062_110_id(t_Strk);//从t_Rtgt结构体中取出062_110_id(入口：t_Rtgt结构体) 成功返回Mode 5 ID,失败返回-1 
//int getAstx_062_110_da(t_Strk);//从t_Rtgt结构体中取出062_110_da(入口：t_Rtgt结构体) 成功返回Authenticated Mode 5 Data,失败返回-1 
//int getAstx_062_110_m1(t_Strk);//从t_Rtgt结构体中取出062_110_m1(入口：t_Rtgt结构体) 成功返回Mode 1 code,失败返回-1 
//int getAstx_062_110_m2(t_Strk);//从t_Rtgt结构体中取出062_110_m2(入口：t_Rtgt结构体) 成功返回Mode 2 code,失败返回-1 
//int getAstx_062_110_m3(t_Strk);//从t_Rtgt结构体中取出062_110_m3(入口：t_Rtgt结构体) 成功返回Mode 3 code,失败返回-1 
//int getAstx_062_110_mc(t_Strk);//从t_Rtgt结构体中取出062_110_mc(入口：t_Rtgt结构体) 成功返回Mode C altitude,失败返回-1 
//int getAstx_062_110_x(t_Strk);//从t_Rtgt结构体中取出062_110_x(入口：t_Rtgt结构体) 成功返回X-pulse,失败返回-1 
int getAstx_062_120_tmc(t_Strk);//从t_Rtgt结构体中取出062_120_tmc(入口：t_Rtgt结构体) 成功返回Mode 2 code associated to the track,失败返回-1 
int getAstx_062_130_geom_alt(t_Strk,double *);//从t_Rtgt结构体中取出062_130_geom_alt(入口：t_Rtgt结构体 出口：Geometric Altitude值（浮点型）单位：meters) 成功返回0,失败返回-1 
int getAstx_062_135_qnh(t_Strk);//从t_Rtgt结构体中取出062_130_qnh(入口：t_Rtgt结构体) 成功返回QNH修正标志,失败返回-1 
int getAstx_062_135_qnh_alt(t_Strk,double *);//从t_Rtgt结构体中取出062_130_qnh_alt(入口：t_Rtgt结构体 出口：Barometric Altitude值（浮点型）) 成功返回0,失败返回-1 
int getAstx_062_136_mfl(t_Strk,double *);//从t_Rtgt结构体中取出062_136_mfl(入口：t_Rtgt结构体 出口：Measured Flight Level值（浮点型）单位：meters) 成功返回0,失败返回-1 
int getAstx_062_185_vx(t_Strk,double *);//从t_Rtgt结构体中取出062_185_vx(入口：t_Rtgt结构体 出口：vx值（浮点型）单位：meters/sec) 成功返回0,失败返回-1 (Cartesian)
int getAstx_062_185_vy(t_Strk,double *);//从t_Rtgt结构体中取出062_185_vy(入口：t_Rtgt结构体 出口：vy值（浮点型）单位：meters/sec) 成功返回0,失败返回-1 (Cartesian)
int getAstx_062_200_tran(t_Strk);//从t_Rtgt结构体中取出062_200_tran(入口：t_Rtgt结构体) 成功返回Transversal Acceleration,失败返回-1 
int getAstx_062_200_long(t_Strk);//从t_Rtgt结构体中取出062_200_long(入口：t_Rtgt结构体) 成功返回Longitudinal Acceleration,失败返回-1 
int getAstx_062_200_vert(t_Strk);//从t_Rtgt结构体中取出062_200_vert(入口：t_Rtgt结构体) 成功返回Vertical Rate,失败返回-1 
int getAstx_062_200_adf(t_Strk);//从t_Rtgt结构体中取出062_200_adf(入口：t_Rtgt结构体) 成功返回Altitude Discrepancy Flag,失败返回-1 
int getAstx_062_210_ax(t_Strk,double *);//从t_Rtgt结构体中取出062_210_ax(入口：t_Rtgt结构体 出口：Calculated Acceleration for ax) 成功返回0,失败返回-1 (Cartesian)
int getAstx_062_210_ay(t_Strk,double *);//从t_Rtgt结构体中取出062_210_ay(入口：t_Rtgt结构体 出口：Calculated Acceleration for ay) 成功返回0,失败返回-1 (Cartesian)
int getAstx_062_220_crcd(t_Strk,double *);//从t_Rtgt结构体中取出062_220_crcd(入口：t_Rtgt结构体 出口：Calculated Rate Of Climb/Descent(浮点型)) 成功返回0,失败返回-1 
int getAstx_062_245_sti(t_Strk);//从t_Rtgt结构体中取出062_245_sti(入口：t_Rtgt结构体 ) 成功返回Callsign's source,失败返回-1 
int getAstx_062_245_targid(t_Strk,char *);//从t_Rtgt结构体中取出062_245_targid(入口：t_Rtgt结构体 出口：Target identification in 8 characters) 成功返回0,失败返回-1 
int getAstx_062_270_length(t_Strk,double *);//从t_Rtgt结构体中取出062_270_length(入口：t_Rtgt结构体 出口：Target's length (浮点型)) 成功返回Target's Length,失败返回-1 
int getAstx_062_270_orient(t_Strk,double *);//从t_Rtgt结构体中取出062_270_orient(入口：t_Rtgt结构体 出口：Target's orient(浮点型) )成功返回0,失败返回-1 
int getAstx_062_270_width(t_Strk,double *);//从t_Rtgt结构体中取出062_270_width(入口：t_Rtgt结构体 出口：Target's width (浮点型)) 成功返回Target's Width,失败返回-1 
int getAstx_062_290_trk(t_Strk,double *);//从t_Rtgt结构体中取出062_290_trk(入口：t_Rtgt结构体 出口：trk(浮点型)) 成功返回0,失败返回-1  （Actual track age since first occurence）
int getAstx_062_290_psr(t_Strk,double *);//从t_Rtgt结构体中取出062_290_psr(入口：t_Rtgt结构体 出口：psr(浮点型)) 成功返回0,失败返回-1 （Age of the last primary detection used to update the track）
int getAstx_062_290_ssr(t_Strk,double *);//从t_Rtgt结构体中取出062_290_ssr(入口：t_Rtgt结构体 出口：ssr(浮点型)) 成功返回0,失败返回-1 （Age of the last secondary detection used to update the track）
int getAstx_062_290_mds(t_Strk,double *);//从t_Rtgt结构体中取出062_290_mds(入口：t_Rtgt结构体 出口：mds(浮点型)) 成功返回0,失败返回-1 （Age of the last Mode S detection used to update the track）
int getAstx_062_290_ads(t_Strk,double *);//从t_Rtgt结构体中取出062_290_ads(入口：t_Rtgt结构体 出口：ads(浮点型)) 成功返回0,失败返回-1 （Age of the last ADS-C report used to update the track）
int getAstx_062_290_es(t_Strk,double *);//从t_Rtgt结构体中取出062_290_es(入口：t_Rtgt结构体 出口：es(浮点型)) 成功返回0,失败返回-1 （Age of the last 1090 Extended Squitter ADS-B report used to update the track）
int getAstx_062_290_vdl(t_Strk,double *);//从t_Rtgt结构体中取出062_290_vdl(入口：t_Rtgt结构体 出口：vdl(浮点型)) 成功返回0,失败返回-1 （Age of the last VDL Mode 4 ADS-B report used to update the track）
int getAstx_062_290_uat(t_Strk,double *);//从t_Rtgt结构体中取出062_290_uat(入口：t_Rtgt结构体 出口：uat(浮点型)) 成功返回0,失败返回-1 （Age of the last UAT ADS-B report used to update the track）
int getAstx_062_290_lop(t_Strk,double *);//从t_Rtgt结构体中取出062_290_lop(入口：t_Rtgt结构体 出口：lop(浮点型)) 成功返回0,失败返回-1 （Age of the last magnetic loop detection）
int getAstx_062_290_mlt(t_Strk,double *);//从t_Rtgt结构体中取出062_290_mlt(入口：t_Rtgt结构体 出口：mlt(浮点型)) 成功返回0,失败返回-1 （Age of the last MLT detection）
int getAstx_062_295_mfl(t_Strk,double *);//从t_Rtgt结构体中取出062_295_mfl(入口：t_Rtgt结构体 出口：mfl(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode C code or barometric altitude from ADS-B used to update the track (I062/136)）
int getAstx_062_295_md1(t_Strk,double *);//从t_Rtgt结构体中取出062_295_md1(入口：t_Rtgt结构体 出口：md1(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode 1 code used to update the track (I062/110)）
int getAstx_062_295_md2(t_Strk,double *);//从t_Rtgt结构体中取出062_295_md2(入口：t_Rtgt结构体 出口：md2(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode 2 code used to update the track (I062/120)）
int getAstx_062_295_mda(t_Strk,double *);//从t_Rtgt结构体中取出062_295_mda(入口：t_Rtgt结构体 出口：mda(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode 3/A code used to update the track (I062/060)）
int getAstx_062_295_md4(t_Strk,double *);//从t_Rtgt结构体中取出062_295_md4(入口：t_Rtgt结构体 出口：md4(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode 4 code used to update the track）
int getAstx_062_295_md5(t_Strk,double *);//从t_Rtgt结构体中取出062_295_md5(入口：t_Rtgt结构体 出口：md5(浮点型)) 成功返回0,失败返回-1 （Age of the last valid and credible Mode 5 code used to update the track (I062/110)）
int getAstx_062_295_mhg(t_Strk,double *);//从t_Rtgt结构体中取出062_295_mhg(入口：t_Rtgt结构体 出口：mhg(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Magnetic Heading” in item 062/380 (Subfield #3)）
int getAstx_062_295_ias(t_Strk,double *);//从t_Rtgt结构体中取出062_295_ias(入口：t_Rtgt结构体 出口：ias(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Indicated Airspeed / Mach Number” in item 062/380 (Subfield #4)）
int getAstx_062_295_tas(t_Strk,double *);//从t_Rtgt结构体中取出062_295_tas(入口：t_Rtgt结构体 出口：tas(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “True Airspeed” in item 062/380 (Subfield #5)）
int getAstx_062_295_sal(t_Strk,double *);//从t_Rtgt结构体中取出062_295_sal(入口：t_Rtgt结构体 出口：sal(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Selected Altitude” in item 062/380 (Subfield #6)）
int getAstx_062_295_fss(t_Strk,double *);//从t_Rtgt结构体中取出062_295_fss(入口：t_Rtgt结构体 出口：fss(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Final State Selected Altitude” in item 062/380 (Subfield #7)）
int getAstx_062_295_tid(t_Strk,double *);//从t_Rtgt结构体中取出062_295_tid(入口：t_Rtgt结构体 出口：tid(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Trajectory Intent” in item 062/380 (Subfield #8)）
int getAstx_062_295_com(t_Strk,double *);//从t_Rtgt结构体中取出062_295_com(入口：t_Rtgt结构体 出口：com(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Communication/ACAS Capability and Flight Status” in item 062/380 (Subfield #10)）
int getAstx_062_295_sab(t_Strk,double *);//从t_Rtgt结构体中取出062_295_sab(入口：t_Rtgt结构体 出口：sab(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Status Reported by ADS-B” in item 062/380 (Subfield #11)）
int getAstx_062_295_acs(t_Strk,double *);//从t_Rtgt结构体中取出062_295_acs(入口：t_Rtgt结构体 出口：acs(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “ACAS Resolution Advisory Report” in item 062/380 (Subfield #12)）
int getAstx_062_295_bvr(t_Strk,double *);//从t_Rtgt结构体中取出062_295_bvr(入口：t_Rtgt结构体 出口：bvr(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Barometric Vertical Rate” in item 062/380 (Subfield #13)）
int getAstx_062_295_gvr(t_Strk,double *);//从t_Rtgt结构体中取出062_295_gvr(入口：t_Rtgt结构体 出口：gvr(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Geometrical Vertical Rate” in item 062/380 (Subfield #14)）
int getAstx_062_295_ran(t_Strk,double *);//从t_Rtgt结构体中取出062_295_ran(入口：t_Rtgt结构体 出口：ran(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Roll Angle” in item 062/380 (Subfield #15)）
int getAstx_062_295_tar(t_Strk,double *);//从t_Rtgt结构体中取出062_295_tar(入口：t_Rtgt结构体 出口：tar(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Track Angle Rate” in item 062/380 (Subfield #16)）
int getAstx_062_295_tan(t_Strk,double *);//从t_Rtgt结构体中取出062_295_tan(入口：t_Rtgt结构体 出口：tan(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Track Angle” in item 062/380 (Subfield #17)）
int getAstx_062_295_gsp(t_Strk,double *);//从t_Rtgt结构体中取出062_295_gsp(入口：t_Rtgt结构体 出口：gsp(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Ground Speed” in item 062/380 (Subfield #18)）
int getAstx_062_295_vun(t_Strk,double *);//从t_Rtgt结构体中取出062_295_vun(入口：t_Rtgt结构体 出口：vun(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Velocity Uncertainty” in item 062/380 (Subfield #19)）
int getAstx_062_295_met(t_Strk,double *);//从t_Rtgt结构体中取出062_295_met(入口：t_Rtgt结构体 出口：met(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Meteorological Data” in item 062/380 (Subfield #20)）
int getAstx_062_295_emc(t_Strk,double *);//从t_Rtgt结构体中取出062_295_emc(入口：t_Rtgt结构体 出口：emc(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Emitter Category” in item 062/380 (Subfield #21)）
int getAstx_062_295_pos(t_Strk,double *);//从t_Rtgt结构体中取出062_295_pos(入口：t_Rtgt结构体 出口：pos(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Position” in item 062/380 (Subfield #23)）
int getAstx_062_295_gal(t_Strk,double *);//从t_Rtgt结构体中取出062_295_gal(入口：t_Rtgt结构体 出口：gal(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Geometric Altitude” in item 062/380 (Subfield #24)）
int getAstx_062_295_pun(t_Strk,double *);//从t_Rtgt结构体中取出062_295_pun(入口：t_Rtgt结构体 出口：pun(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Position Uncertainty” in item 062/380 (Subfield #25)）
int getAstx_062_295_mb(t_Strk,double *);//从t_Rtgt结构体中取出062_295_mb(入口：t_Rtgt结构体 出口：mb(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Mode S MB Data” in item 062/380 (Subfield #22)）
int getAstx_062_295_iar(t_Strk,double *);//从t_Rtgt结构体中取出062_295_iar(入口：t_Rtgt结构体 出口：iar(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Indicated Airspeed” in item 062/380 (Subfield #26)）
int getAstx_062_295_mac(t_Strk,double *);//从t_Rtgt结构体中取出062_295_mac(入口：t_Rtgt结构体 出口：mac(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Mach Number” in item 062/380 (Subfield #27)）
int getAstx_062_295_bps(t_Strk,double *);//从t_Rtgt结构体中取出062_295_bps(入口：t_Rtgt结构体 出口：bps(浮点型)) 成功返回0,失败返回-1 （Age of the DAP “Barometric Pressure Setting” in item 062/380 (Subfield #28)）
int getAstx_062_300_vfi(t_Strk);//从t_Rtgt结构体中取出062_300_vfi(入口：t_Rtgt结构体) 成功返回Vehicle Fleet Identification,失败返回-1 （Vehicle fleet identification number）
int getAstx_062_340_sac(t_Strk);//从t_Rtgt结构体中取出062_340_sac(入口：t_Rtgt结构体) 成功返回System Area Code,失败返回-1 （）
int getAstx_062_340_sic(t_Strk);//从t_Rtgt结构体中取出062_340_sic(入口：t_Rtgt结构体) 成功返回System Identification Code,失败返回-1 （）
int getAstx_062_340_rho(t_Strk,double *);//从t_Rtgt结构体中取出062_340_rho(入口：t_Rtgt结构体 出口：rho(浮点型)) 成功返回0,失败返回-1 （Measured distance）
int getAstx_062_340_theta(t_Strk,double *);//从t_Rtgt结构体中取出062_340_theta(入口：t_Rtgt结构体 出口：theta(浮点型)) 成功返回0,失败返回-1 （Measured azimuth）
int getAstx_062_340_height(t_Strk,double *);//从t_Rtgt结构体中取出062_340_height(入口：t_Rtgt结构体 出口：height(浮点型)) 成功返回0,失败返回-1 （Measured 3-D Height）
int getAstx_062_340_mcv(t_Strk);//从t_Rtgt结构体中取出062_340_mcv(入口：t_Rtgt结构体) 成功返回Mode C Code'V值,失败返回-1 （Mode C Code）
int getAstx_062_340_mcg(t_Strk);//从t_Rtgt结构体中取出062_340_mcg(入口：t_Rtgt结构体) 成功返回Mode C Code'G值,失败返回-1 （Mode C Code）
int getAstx_062_340_mcfl(t_Strk,double *);//从t_Rtgt结构体中取出062_340_mcfl(入口：t_Rtgt结构体 出口：Mode C Code'flight level(浮点型) 单位：meters) 成功返回HEIGHT,失败返回-1 （Mode C Code）
int getAstx_062_340_mav(t_Strk);//从t_Rtgt结构体中取出062_340_mav(入口：t_Rtgt结构体) 成功返回Mode 3/A Code'V的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_mag(t_Strk);//从t_Rtgt结构体中取出062_340_mag(入口：t_Rtgt结构体) 成功返回Mode 3/A Code'G的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_mal(t_Strk);//从t_Rtgt结构体中取出062_340_mal(入口：t_Rtgt结构体) 成功返回Mode 3/A Code'L的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_macode(t_Strk);//从t_Rtgt结构体中取出062_340_macode(入口：t_Rtgt结构体) 成功返回Mode 3/A reply under the form of 4 digits in octal representation的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_matype(t_Strk);//从t_Rtgt结构体中取出062_340_matype(入口：t_Rtgt结构体) 成功返回Report Type的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_masim(t_Strk);//从t_Rtgt结构体中取出062_340_masim(入口：t_Rtgt结构体) 成功返回Simulated target report的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_marab(t_Strk);//从t_Rtgt结构体中取出062_340_marab(入口：t_Rtgt结构体) 成功返回Report from target transponder的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_340_matst(t_Strk);//从t_Rtgt结构体中取出062_340_matst(入口：t_Rtgt结构体) 成功返回Test target report的值,失败返回-1 （Mode 3/A Code）
int getAstx_062_380_targadr(t_Strk,char *);//从t_Rtgt结构体中取出062_380_adr(入口：t_Rtgt结构体 出口：Target Address) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_targid(t_Strk,char *);//从t_Rtgt结构体中取出062_380_targid(入口：t_Rtgt结构体 出口：Target Identification) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_mag(t_Strk,double *);//从t_Rtgt结构体中取出062_380_targid(入口：t_Rtgt结构体 出口：Magnetic Heading) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_ispd(t_Strk,double *);//从t_Rtgt结构体中取出062_380_ispd(入口：t_Rtgt结构体 出口：Indicated AirSpeed) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_tspd(t_Strk,double *);//从t_Rtgt结构体中取出062_380_tspd(入口：t_Rtgt结构体 出口：True AirSpeed) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_sas(t_Strk);//从t_Rtgt结构体中取出062_380_sas(入口：t_Rtgt结构体) 成功返回sas,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_src(t_Strk);//从t_Rtgt结构体中取出062_380_src(入口：t_Rtgt结构体) 成功返回src,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_salt(t_Strk,double *);//从t_Rtgt结构体中取出062_380_salt(入口：t_Rtgt结构体 出口：Selected Altitude) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_mv(t_Strk);//从t_Rtgt结构体中取出062_380_mv(入口：t_Rtgt结构体) 成功返回mv(Manage Vertical Mode),失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_ah(t_Strk);//从t_Rtgt结构体中取出062_380_ah(入口：t_Rtgt结构体) 成功返回ah(Altitude Hold),失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_am(t_Strk);//从t_Rtgt结构体中取出062_380_am(入口：t_Rtgt结构体) 成功返回am(Approach Mode),失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_falt(t_Strk,double *);//从t_Rtgt结构体中取出062_380_falt(入口：t_Rtgt结构体 出口：Final State Selected Altitude) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_nav(t_Strk);//从t_Rtgt结构体中取出062_380_nav(入口：t_Rtgt结构体) 成功返回nav,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_nvb(t_Strk);//从t_Rtgt结构体中取出062_380_nvb(入口：t_Rtgt结构体) 成功返回nvb,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tca(t_Strk);//从t_Rtgt结构体中取出062_380_tca(入口：t_Rtgt结构体) 成功返回tca,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_nc(t_Strk);//从t_Rtgt结构体中取出062_380_nc(入口：t_Rtgt结构体) 成功返回nc,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tcpno(t_Strk);//从t_Rtgt结构体中取出062_380_tcpno(入口：t_Rtgt结构体) 成功返回TCP number,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tralt(t_Strk,double *);//从t_Rtgt结构体中取出062_380_tralt(入口：t_Rtgt结构体 出口：Trajectory Intent Data's Altitude) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_trlat(t_Strk,double *);//从t_Rtgt结构体中取出062_380_trlat(入口：t_Rtgt结构体 出口：Trajectory Intent Data's Latitude in WGS - 84) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_trlon(t_Strk,double *);//从t_Rtgt结构体中取出062_380_trlon(入口：t_Rtgt结构体 出口：Trajectory Intent Data's Longitude in WGS - 84) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ptype(t_Strk);//从t_Rtgt结构体中取出062_380_ptype(入口：t_Rtgt结构体) 成功返回Point Type,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_td(t_Strk);//从t_Rtgt结构体中取出062_380_td(入口：t_Rtgt结构体) 成功返回TD,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tra(t_Strk);//从t_Rtgt结构体中取出062_380_tra(入口：t_Rtgt结构体) 成功返回Turn Radius Availabilty,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_toa(t_Strk);//从t_Rtgt结构体中取出062_380_toa(入口：t_Rtgt结构体) 成功返回TOV available,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tov(t_Strk);//从t_Rtgt结构体中取出062_380_tov(入口：t_Rtgt结构体) 成功返回Time Over Point,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ttr(t_Strk);//从t_Rtgt结构体中取出062_380_ttr(入口：t_Rtgt结构体) 成功返回TCP Turn radius,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_com(t_Strk);//从t_Rtgt结构体中取出062_380_com(入口：t_Rtgt结构体) 成功返回Communications capability of the transponder,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_stat(t_Strk);//从t_Rtgt结构体中取出062_380_stat(入口：t_Rtgt结构体) 成功返回Flight Status,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_ssc(t_Strk);//从t_Rtgt结构体中取出062_380_ssc(入口：t_Rtgt结构体) 成功返回Specific service capability,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_arc(t_Strk);//从t_Rtgt结构体中取出062_380_arc(入口：t_Rtgt结构体) 成功返回Altitude reporting capability,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_aic(t_Strk);//从t_Rtgt结构体中取出062_380_aic(入口：t_Rtgt结构体) 成功返回Aircraft identification capability,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_ba(t_Strk);//从t_Rtgt结构体中取出062_380_ba(入口：t_Rtgt结构体) 成功返回BDS 1,0 bit 16,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_bb(t_Strk);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体) 成功返回BDS 1,0 bits 37/40,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ac(t_Strk);//从t_Rtgt结构体中取出062_380_ac(入口：t_Rtgt结构体) 成功返回ACAS operational,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_mn(t_Strk);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体) 成功返回Multiple navigational aids operating,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_dc(t_Strk);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体) 成功返回Differential correction,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_gbs(t_Strk);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体) 成功返回Transponder Ground Bit set,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_stat(t_Strk);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体) 成功返回Flight Status,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_mbd(t_Strk,char *);//从t_Rtgt结构体中取出062_380_bb(入口：t_Rtgt结构体 出口：MB Data) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_bvr(t_Strk,double *);//从t_Rtgt结构体中取出062_380_bvr(入口：t_Rtgt结构体 出口：Barometric Vertical Rate in two’s complement) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_gvr(t_Strk,double *);//从t_Rtgt结构体中取出062_380_gvr(入口：t_Rtgt结构体 出口：Geometric Vertical Rate in two’s complement form) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_roa(t_Strk,double *);//从t_Rtgt结构体中取出062_380_roa(入口：t_Rtgt结构体 出口：Roll Angle) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ti(t_Strk);//从t_Rtgt结构体中取出062_380_ti(入口：t_Rtgt结构体) 成功返回Turn Indicator,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_rot(t_Strk,double *);//从t_Rtgt结构体中取出062_380_rang(入口：t_Rtgt结构体 出口：Rate of Turn) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tang(t_Strk,double *);//从t_Rtgt结构体中取出062_380_tang(入口：t_Rtgt结构体 出口：Track Angle) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_gspd(t_Strk,double *);//从t_Rtgt结构体中取出062_380_tang(入口：t_Rtgt结构体 出口：Track Angle) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_vnc(t_Strk);//从t_Rtgt结构体中取出062_380_vnc(入口：t_Rtgt结构体) 成功返回Velocity Uncertainty Category,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ws(t_Strk);//从t_Rtgt结构体中取出062_380_ws(入口：t_Rtgt结构体) 成功返回Met Data's WS,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_wd(t_Strk);//从t_Rtgt结构体中取出062_380_wd(入口：t_Rtgt结构体) 成功返回Met Data's WD,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_tmp(t_Strk);//从t_Rtgt结构体中取出062_380_tmp(入口：t_Rtgt结构体) 成功返回Met Data's TMP,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_trb(t_Strk);//从t_Rtgt结构体中取出062_380_trb(入口：t_Rtgt结构体) 成功返回Met Data's TRB,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_wspd(t_Strk,double *);//从t_Rtgt结构体中取出062_380_trb(入口：t_Rtgt结构体 出口：Met Data's TRB(浮点型)) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_wdir(t_Strk,double *);//从t_Rtgt结构体中取出062_380_wdir(入口：t_Rtgt结构体 出口：Met Data's Wind Direction(浮点型)) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_temp(t_Strk,double *);//从t_Rtgt结构体中取出062_380_temp(入口：t_Rtgt结构体 出口：Met Data's Temperature(浮点型)) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_turb(t_Strk);//从t_Rtgt结构体中取出062_380_turb(入口：t_Rtgt结构体) 成功返回Met Data's Turbulence(0-15级),失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ecat(t_Strk);//从t_Rtgt结构体中取出062_380_ecat(入口：t_Rtgt结构体) 成功返回Emitter Category(1-24),失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_lat(t_Strk,double *);//从t_Rtgt结构体中取出062_380_lat(入口：t_Rtgt结构体 出口：Latitude in WGS - 84) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_lon(t_Strk,double *);//从t_Rtgt结构体中取出062_380_lon(入口：t_Rtgt结构体 出口：Longitude in WGS - 84) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_alt(t_Strk,double *);//从t_Rtgt结构体中取出062_380_alt(入口：t_Rtgt结构体 出口：Geometric Altitude) 成功返回0,失败返回-1 （Aircraft Derived Data）
int getAstx_062_380_pun(t_Strk);//从t_Rtgt结构体中取出062_380_pun(入口：t_Rtgt结构体) 成功返回Position Uncertainty,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_mbs(t_Strk,char *);//从t_Rtgt结构体中取出062_380_pun(入口：t_Rtgt结构体 出口：MODE S MB DATA(7个字符，56位)) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_bds1(t_Strk);//从t_Rtgt结构体中取出062_380_bds1(入口：t_Rtgt结构体) 成功返回Comm B data Buffer Store 1 Address,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_bds2(t_Strk);//从t_Rtgt结构体中取出062_380_bds2(入口：t_Rtgt结构体) 成功返回Comm B data Buffer Store 2 Address,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_ispd(t_Strk,double *);//从t_Rtgt结构体中取出062_380_ispd(入口：t_Rtgt结构体 出口：Indicated Airspeed) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_mach(t_Strk,double *);//从t_Rtgt结构体中取出062_380_mach(入口：t_Rtgt结构体 出口：Mach Number) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_380_bps(t_Strk,double *);//从t_Rtgt结构体中取出062_380_bps(入口：t_Rtgt结构体 出口：Barometric Pressure Setting) 成功返回0,失败返回-1 （Aircraft Derived Data）
//int getAstx_062_390_sac(t_Strk);//从t_Rtgt结构体中取出062_390_sac(入口：t_Rtgt结构体) 成功返回System Area Code,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_sic(t_Strk);//从t_Rtgt结构体中取出062_390_sic(入口：t_Rtgt结构体) 成功返回System Identity Code,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_csign(t_Strk,char *);//从t_Rtgt结构体中取出062_390_csign(入口：t_Rtgt结构体 出口：Callsign) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_typ(t_Strk);//从t_Rtgt结构体中取出062_390_typ(入口：t_Rtgt结构体) 成功返回IFPS_FLIGHT_ID's TYP,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_nbr(t_Strk);//从t_Rtgt结构体中取出062_390_nbr(入口：t_Rtgt结构体) 成功返回IFPS_FLIGHT_ID's Number(0-99999999),失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_atp(t_Strk);//从t_Rtgt结构体中取出062_390_atp(入口：t_Rtgt结构体) 成功返回Flight Category's Air Traffic type,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_fr(t_Strk);//从t_Rtgt结构体中取出062_390_fr(入口：t_Rtgt结构体) 成功返回Flight Category's Flight Rules,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_rvsm(t_Strk);//从t_Rtgt结构体中取出062_390_rvsm(入口：t_Rtgt结构体) 成功返回Flight Category's RVSM,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_hpr(t_Strk);//从t_Rtgt结构体中取出062_390_hpr(入口：t_Rtgt结构体) 成功返回Flight Category's HPR,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_tac(t_Strk,char *);//从t_Rtgt结构体中取出062_390_tac(入口：t_Rtgt结构体 出口：Type of Aircraft（如：B777，A320之类）) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_wtc(t_Strk,char *);//从t_Rtgt结构体中取出062_390_tac(入口：t_Rtgt结构体 出口：Wake Turbulence Category(L = Light,M = Medium,H = Heavy,J = “Super”)) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_dep(t_Strk,char *);//从t_Rtgt结构体中取出062_390_dep(入口：t_Rtgt结构体 出口：Departure Airport(起飞机场四字码)) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_des(t_Strk,char *);//从t_Rtgt结构体中取出062_390_des(入口：t_Rtgt结构体 出口：Destination Airport(目的机场四字码)) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_rwy(t_Strk,char *);//从t_Rtgt结构体中取出062_390_rwy(入口：t_Rtgt结构体 出口：Runway Designation(跑道编号)) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_cfl(t_Strk,double *);//从t_Rtgt结构体中取出062_390_cfl(入口：t_Rtgt结构体 出口：Current Cleared Flight Level(跑道编号)) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_gid(t_Strk);//从t_Rtgt结构体中取出062_390_gid(入口：t_Rtgt结构体) 成功返回8-bit group Identification code,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_pid(t_Strk);//从t_Rtgt结构体中取出062_390_pid(入口：t_Rtgt结构体) 成功返回8-bit Control Position identification code,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_typ(t_Strk);//从t_Rtgt结构体中取出062_390_typ(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's type,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_day(t_Strk);//从t_Rtgt结构体中取出062_390_day(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's DAY,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_hor(t_Strk);//从t_Rtgt结构体中取出062_390_hor(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's Hours, from 0 to 23,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_min(t_Strk);//从t_Rtgt结构体中取出062_390_min(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's Minutes, from 0 to 59,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_avs(t_Strk);//从t_Rtgt结构体中取出062_390_avs(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's Seconds available or Seconds not available, from 0 to 59,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_sec(t_Strk);//从t_Rtgt结构体中取出062_390_sec(入口：t_Rtgt结构体) 成功返回Time of Departure / Arrival's Seconds, from 0 to 59,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_stand(t_Strk,char *);//从t_Rtgt结构体中取出062_390_stand(入口：t_Rtgt结构体 出口：Aircraft Stand) 成功返回Aircraft Stand,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_standst(t_Strk);//从t_Rtgt结构体中取出062_390_standst(入口：t_Rtgt结构体) 成功返回Stand Status,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_idep(t_Strk,char *);//从t_Rtgt结构体中取出062_390_idep(入口：t_Rtgt结构体 出口：Standard Instrument Departure) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_iarr(t_Strk,char *);//从t_Rtgt结构体中取出062_390_iarr(入口：t_Rtgt结构体 出口：Standard Instrument Arrival) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_va(t_Strk);//从t_Rtgt结构体中取出062_390_va(入口：t_Rtgt结构体) 成功返回Pre-Emergency Mode 3/A's Mode 3/A available flag,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_mrr(t_Strk,char *);//从t_Rtgt结构体中取出062_390_mrr(入口：t_Rtgt结构体 出口：Mode-3/A reply in octal representation) 成功返回0,失败返回-1 （Flight Plan Related Data）
//int getAstx_062_390_pec(t_Strk,char *);//从t_Rtgt结构体中取出062_390_pec(入口：t_Rtgt结构体 出口：Pre-Emergency Callsign) 成功返回0,失败返回-1 （Flight Plan Related Data）
//for asterix cat062 start for v1.17
//for COVERT CAT021->CAT062 start
int initI062(uint8_t *);//初始化CAT062结构并初始化SFPEC（入口：uint8_t数组）成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int covI062_XXX(uint8_t *,int,int);//Signal Amplitude(fixed length:1)(入口：uint8_t数组，偏移pos,值（int）)成功返回0，失败返回-1
int mergI062(uint8_t *);//merge cat062 message(cat+len+binarry)(入口：uint8_t数组)成功返回0，失败返回-1
//for COVERT CAT021->CAT062 start
//for asterix cat004 start for v1.9
int getAstx_004_000_typ(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_000_typ(入口：t_Safe_Net_msg结构体) 成功返回Message Type,失败返回-1 
int getAstx_004_010_sac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_010_sac(入口：t_Safe_Net_msg结构体) 成功返回Data Source Identifier's sac,失败返回-1 (826 I004/010)
int getAstx_004_010_sic(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_010_sic(入口：t_Safe_Net_msg结构体) 成功返回Data Source Identifier's sic,失败返回-1 (826 I004/010)
int getAstx_004_015_sac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_015_sac(入口：t_Safe_Net_msg结构体) 成功返回SDPS Identifier's sac,失败返回-1 
int getAstx_004_015_sic(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_015_sic(入口：t_Safe_Net_msg结构体) 成功返回SDPS Identifier's sic,失败返回-1 
int getAstx_004_020_tod(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_020_tod(入口：t_Safe_Net_msg结构体 出口：Time of Message（hh:mm:ss.sss）) 成功返回0,失败返回-1 
int getAstx_004_021_typ(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_typ(入口：t_Safe_Net_msg结构体) 成功返回target report desc's typ,失败返回-1 (826 I004/020)
int getAstx_004_021_sim(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_sim(入口：t_Safe_Net_msg结构体) 成功返回target report desc's sim,失败返回-1 (826 I004/020)
int getAstx_004_021_psr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_psr(入口：t_Safe_Net_msg结构体) 成功返回target report desc's psr,失败返回-1 (826 I004/020)
int getAstx_004_021_spi(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_spi(入口：t_Safe_Net_msg结构体) 成功返回target report desc's spi,失败返回-1 (826 I004/020)
int getAstx_004_021_fip(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_fip(入口：t_Safe_Net_msg结构体) 成功返回target report desc's fip,失败返回-1 (826 I004/020)
int getAstx_004_021_emg(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_emg(入口：t_Safe_Net_msg结构体) 成功返回target report desc's emg,失败返回-1 (826 I004/020)
int getAstx_004_021_d(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_d(入口：t_Safe_Net_msg结构体) 成功返回target report desc's d,失败返回-1 (826 I004/020)
int getAstx_004_021_mi(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_mi(入口：t_Safe_Net_msg结构体) 成功返回target report desc's mi,失败返回-1 (826 I004/020)
int getAstx_004_021_pl(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_021_pl(入口：t_Safe_Net_msg结构体) 成功返回target report desc's pl,失败返回-1 (826 I004/020)
int getAstx_004_030_trn1(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_030_trn1(入口：t_Safe_Net_msg结构体) 成功返回Track Number 1,失败返回-1 
int getAstx_004_035_trn2(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_035_trn2(入口：t_Safe_Net_msg结构体) 成功返回Track Number 2,失败返回-1 
int getAstx_004_040_arid(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_040_arid(入口：t_Safe_Net_msg结构体) 成功返回Alert Identifier(0 to 65535),失败返回-1 
int getAstx_004_042_lat(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_042_lat(入口：t_Safe_Net_msg结构体 出口：latitude(单位:度)) 成功返回0,失败返回-1   (826 I004/042)
int getAstx_004_042_lon(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_042_lon(入口：t_Safe_Net_msg结构体 出口：longitude(单位:度)) 成功返回0,失败返回-1  (826 I004/042)
int getAstx_004_045_sta(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_045_sta(入口：t_Safe_Net_msg结构体) 成功返回Alert Status,失败返回-1 
int getAstx_004_050_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_050_v(入口：t_Safe_Net_msg结构体) 成功返回mode 2 info's V,失败返回-1 (826 I004/050)
int getAstx_004_050_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_050_g(入口：t_Safe_Net_msg结构体) 成功返回mode 2 info's G,失败返回-1 (826 I004/050)
int getAstx_004_050_l(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_050_l(入口：t_Safe_Net_msg结构体) 成功返回mode 2 info's L,失败返回-1 (826 I004/050)
int getAstx_004_060_mrva(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_mrva(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's MRVA,失败返回-1 
int getAstx_004_060_ramld(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ramld(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's RAMLD,失败返回-1 
int getAstx_004_060_ramhd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ramhd(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's RAMHD,失败返回-1 
int getAstx_004_060_msaw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_msaw(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's MSAW,失败返回-1 
int getAstx_004_060_apw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_apw(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's APW,失败返回-1 
int getAstx_004_060_clam(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_clam(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's CLAM,失败返回-1 
int getAstx_004_060_stca(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_stca(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's STCA,失败返回-1 
int getAstx_004_060_apm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_apm(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's APM,失败返回-1 
int getAstx_004_060_rimca(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_rimca(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's RIMCA,失败返回-1 
int getAstx_004_060_acasra(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_acasra(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's ACASRA,失败返回-1 
int getAstx_004_060_ntca(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ntca(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's NTCA,失败返回-1 
int getAstx_004_060_dg(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_dg(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's DG,失败返回-1 
int getAstx_004_060_of(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_of(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's OF,失败返回-1 
int getAstx_004_060_ol(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ol(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's OL,失败返回-1 
int getAstx_004_060_aiw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_aiw(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's AIW,失败返回-1 
int getAstx_004_060_paiw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_paiw(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's pAIW,失败返回-1 
int getAstx_004_060_ocat(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ocat(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's OCAT),失败返回-1 
int getAstx_004_060_sam(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_sam(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's SAM),失败返回-1 
int getAstx_004_060_vcd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_vcd(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's VCD),失败返回-1 
int getAstx_004_060_cham(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_cham(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's CHAM),失败返回-1 
int getAstx_004_060_dsam(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_dsam(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's DSAM),失败返回-1 
int getAstx_004_060_dbpsm_arr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_dbpsm_arr(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's DBPSM ARR),失败返回-1 
int getAstx_004_060_dbpsm_dep(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_dbpsm_dep(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's DBPSM DEP),失败返回-1 
int getAstx_004_060_dbpsm_tl(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_dbpsm_tl(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's DBPSM TL),失败返回-1 
int getAstx_004_060_vram_crm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_vram_crm(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's VRAM CRM),失败返回-1 
int getAstx_004_060_vram_vtm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_vram_vtm(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's VRAM VTM),失败返回-1 
int getAstx_004_060_vram_vrm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_vram_vrm(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's VRAM VRM),失败返回-1 
int getAstx_004_060_ham_ad(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ham_ad(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's HAM AD),失败返回-1 
int getAstx_004_060_ham_rd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ham_rd(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's HAM RD,失败返回-1 
int getAstx_004_060_ham_vd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ham_vd(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's HAM VD),失败返回-1 
int getAstx_004_060_hvi(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_hvi(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's HVI),失败返回-1 
int getAstx_004_060_ltw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_ltw(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's LTW),失败返回-1 
int getAstx_004_060_vpm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_060_vpm(入口：t_Safe_Net_msg结构体) 成功返回Safety Net Function & System Status's VPM),失败返回-1 
int getAstx_004_070_tc(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_070_tc(入口：t_Safe_Net_msg结构体 出口：Time to Conflict（hh:mm:ss.sss）) 成功返回0,失败返回-1 
int getAstx_004_070_tca(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_070_tca(入口：t_Safe_Net_msg结构体 出口：Time to Closest Approach（hh:mm:ss.sss）) 成功返回0,失败返回-1 
int getAstx_004_070_chs(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_070_chs(入口：t_Safe_Net_msg结构体 出口：Current Horizontal Separation（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_070_mhs(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_070_mhs(入口：t_Safe_Net_msg结构体 出口：Estimated Minimum Horizontal Separation(unit:meters)) 成功返回0,失败返回-1 
int getAstx_004_070_cvs(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_070_cvs(入口：t_Safe_Net_msg结构体 出口：Current Vertical Separation(unit:meters)) 成功返回0,失败返回-1 
int getAstx_004_070_mvs(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_070_mvs(入口：t_Safe_Net_msg结构体 出口：Estimated Minimum Vertical Separation(unit:meters)) 成功返回0,失败返回-1 
int getAstx_004_071_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_071_v(入口：t_Safe_Net_msg结构体) 成功返回mode 3/A code's V,失败返回-1 (826 I004/070)
int getAstx_004_071_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_071_g(入口：t_Safe_Net_msg结构体) 成功返回mode 3/A code's G,失败返回-1 (826 I004/070)
int getAstx_004_071_l(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_071_l(入口：t_Safe_Net_msg结构体) 成功返回mode 3/A code's L,失败返回-1 (826 I004/070)
int getAstx_004_071_m3ac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_071_m3ac(入口：t_Safe_Net_msg结构体) 成功返回mode 3/A code's code,失败返回-1 (826 I004/070)
int getAstx_004_074_ldev(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_074_ldev(入口：t_Safe_Net_msg结构体 出口：Longitudinal Deviation（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_075_ddev(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_075_ddev(入口：t_Safe_Net_msg结构体 出口：Transversal Distance Deviation（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_076_vdev(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_076_vdev(入口：t_Safe_Net_msg结构体 出口：Vertical Deviation（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_090_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_090_v(入口：t_Safe_Net_msg结构体) 成功返回mode c's V,失败返回-1 (826 I004/090)
int getAstx_004_090_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_090_g(入口：t_Safe_Net_msg结构体) 成功返回mode c's G,失败返回-1 (826 I004/090)
int getAstx_004_090_hgt(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_090_hgt(入口：t_Safe_Net_msg结构体 出口：mode c's height（unit:meters）) 成功返回0,失败返回-1 (826 I004/090)
int getAstx_004_091_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_091_v(入口：t_Safe_Net_msg结构体) 成功返回plan height's V,失败返回-1 (826 I004/091)
int getAstx_004_091_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_091_g(入口：t_Safe_Net_msg结构体) 成功返回plan height's G,失败返回-1 (826 I004/091)
int getAstx_004_091_hgt(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_091_hgt(入口：t_Safe_Net_msg结构体 出口：plan height's height（unit:meters）) 成功返回0,失败返回-1 (826 I004/091)
int getAstx_004_092_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_092_v(入口：t_Safe_Net_msg结构体) cleared height's V,失败返回-1 (826 I004/092)
int getAstx_004_092_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_092_g(入口：t_Safe_Net_msg结构体) 成功返回cleared height's G,失败返回-1 (826 I004/092)
int getAstx_004_092_hgt(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_092_hgt(入口：t_Safe_Net_msg结构体 出口：cleared height's height（unit:meters）) 成功返回0,失败返回-1 (826 I004/092)
int getAstx_004_093_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_093_v(入口：t_Safe_Net_msg结构体) 成功返回measured height's V,失败返回-1 (826 I004/093)
int getAstx_004_093_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_093_g(入口：t_Safe_Net_msg结构体) 成功返回measured height's G,失败返回-1 (826 I004/093)
int getAstx_004_093_hgt(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_093_hgt(入口：t_Safe_Net_msg结构体 出口：measured height's height（unit:meters）) 成功返回0,失败返回-1 (826 I004/093)
int getAstx_004_094_v(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_094_v(入口：t_Safe_Net_msg结构体) 成功返回barometric height's V,失败返回-1 (826 I004/094)
int getAstx_004_094_g(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_094_g(入口：t_Safe_Net_msg结构体) 成功返回barometric height's G,失败返回-1 (826 I004/094)
int getAstx_004_094_hgt(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_094_hgt(入口：t_Safe_Net_msg结构体 出口：barometric height's height（unit:meters）) 成功返回0,失败返回-1 (826 I004/094)
int getAstx_004_100_an(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_an(入口：t_Safe_Net_msg结构体 出口：Area Name（最大8位长）) 成功返回0,失败返回-1 
int getAstx_004_100_can(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_can(入口：t_Safe_Net_msg结构体 出口：Crossing Area Name（最大7位长）) 成功返回0,失败返回-1 
int getAstx_004_100_rt1(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_rt1(入口：t_Safe_Net_msg结构体 出口：Runway/Taxiway Designator 1（最大7位长）) 成功返回0,失败返回-1 
int getAstx_004_100_rt2(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_rt2(入口：t_Safe_Net_msg结构体 出口：Runway/Taxiway Designator 2（最大7位长）) 成功返回0,失败返回-1 
int getAstx_004_100_sb(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_sb(入口：t_Safe_Net_msg结构体 出口：Stop Bar Designator（最大7位长）) 成功返回0,失败返回-1 
int getAstx_004_100_g(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_100_g(入口：t_Safe_Net_msg结构体 出口：Gate Designator（最大7位长）) 成功返回0,失败返回-1 
int getAstx_004_110_cent(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_110_cent(入口：t_Safe_Net_msg结构体) 成功返回FDPS Sector Control Identification's Centre identification code,失败返回-1 
int getAstx_004_110_post(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_110_post(入口：t_Safe_Net_msg结构体) 成功返回FDPS Sector Control Identification's Control position identification code,失败返回-1 
int getAstx_004_120_mas(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_mas(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's MAS),失败返回-1 
int getAstx_004_120_cas(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_cas(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's CAS),失败返回-1 
int getAstx_004_120_fld(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_fld(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's FLD),失败返回-1 
int getAstx_004_120_fvd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_fvd(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's FVD),失败返回-1 
int getAstx_004_120_type(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_type(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's Type),失败返回-1 
int getAstx_004_120_cross(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_cross(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's Cross),失败返回-1 
int getAstx_004_120_div(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_div(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's Div),失败返回-1 
int getAstx_004_120_rrc(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_rrc(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's RRC),失败返回-1 
int getAstx_004_120_rtc(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_rtc(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's RTC),失败返回-1 
int getAstx_004_120_mrva(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_mrva(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's MRVA),失败返回-1 
int getAstx_004_120_vram_crm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_vram_crm(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's VRAM CRM),失败返回-1 
int getAstx_004_120_vram_vrm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_vram_vrm(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's VRAM VRM),失败返回-1 
int getAstx_004_120_vram_vtm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_vram_vtm(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's VRAM VTM),失败返回-1 
int getAstx_004_120_ham_hd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_ham_hd(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's HAM HD),失败返回-1 
int getAstx_004_120_ham_rd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_ham_rd(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's HAM RD),失败返回-1 
int getAstx_004_120_ham_vd(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_ham_vd(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's HAM VD),失败返回-1 
int getAstx_004_120_dbpsm_arr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_dbpsm_arr(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's DBPSM ARR),失败返回-1 
int getAstx_004_120_dbpsm_dep(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_dbpsm_dep(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's DBPSM DEP),失败返回-1 
int getAstx_004_120_dbpsm_tl(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_dbpsm_tl(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's DBPSM TL),失败返回-1 
int getAstx_004_120_aiw(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_aiw(入口：t_Safe_Net_msg结构体) 成功返回Conflict Nature's AIW),失败返回-1 
int getAstx_004_120_tid(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_tid(入口：t_Safe_Net_msg结构体) 成功返回Conflict classification's TABLE ID),失败返回-1 
int getAstx_004_120_ccp(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_ccp(入口：t_Safe_Net_msg结构体) 成功返回Conflict classification's CCP),失败返回-1 
int getAstx_004_120_cs(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_120_cs(入口：t_Safe_Net_msg结构体) 成功返回Conflict classification's CS),失败返回-1 
int getAstx_004_120_cp(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_120_cp(入口：t_Safe_Net_msg结构体 出口：Conflict probability) 成功返回0,失败返回-1 
int getAstx_004_120_dur(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_120_dur(入口：t_Safe_Net_msg结构体 出口：Conflict duration) 成功返回0,失败返回-1 
int getAstx_004_141_tod(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_141_tod(入口：t_Safe_Net_msg结构体 出口：time of day(hh:mm:ss.sss)) 成功返回0,失败返回-1 (826 I004/141)
int getAstx_004_161_trn(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_161_trn(入口：t_Safe_Net_msg结构体) 成功返回track number,失败返回-1 (826 I004/161)
int getAstx_004_170_airid(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_170_airid(入口：t_Safe_Net_msg结构体 出口：Aircraft Identifier 1) 成功返回0,失败返回-1 
int getAstx_004_170_m3ac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_m3ac(入口：t_Safe_Net_msg结构体) 成功返回Mode 3/A Code Aircraft 1,失败返回-1 
int getAstx_004_170_lon(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_lon(入口：t_Safe_Net_msg结构体 出口：Conflict Longitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_170_lat(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_lat(入口：t_Safe_Net_msg结构体 出口：Conflict Latitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_170_alt(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_alt(入口：t_Safe_Net_msg结构体 出口：Conflict Altitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_170_x(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_x(入口：t_Safe_Net_msg结构体 出口：X-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_170_y(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_y(入口：t_Safe_Net_msg结构体 出口：Y-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_170_z(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_z(入口：t_Safe_Net_msg结构体 出口：Z-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_170_tota(t_Safe_Net_msg,char         *);//从t_Rtgt结构体中取出004_170_tota(入口：t_Safe_Net_msg结构体 出口：TIME TO THRESHOLD) 成功返回0,失败返回-1 
int getAstx_004_170_dota(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_170_dota(入口：t_Safe_Net_msg结构体 出口：DISTANCE TO THRESHOLD) 成功返回0,失败返回-1 
int getAstx_004_170_gat(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_gat(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's GAT),失败返回-1 
int getAstx_004_170_fr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_fr(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's FR),失败返回-1 
int getAstx_004_170_rvsm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_rvsm(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's RVSM),失败返回-1 
int getAstx_004_170_hpr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_hpr(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's HPR,失败返回-1 
int getAstx_004_170_cdm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_cdm(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's CDM,失败返回-1 
int getAstx_004_170_pri(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_pri(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's PRI,失败返回-1 
int getAstx_004_170_gv(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_gv(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 1's GV,失败返回-1 
int getAstx_004_170_msid(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_170_msid(入口：t_Safe_Net_msg结构体 出口：Mode-S Identifier Aircraft 1(最长8位)) 成功返回0,失败返回-1 
int getAstx_004_170_fpnum(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_170_fpnum(入口：t_Safe_Net_msg结构体) 成功返回Flight Plan Number Aircraft 1（0 to 99999999）,失败返回-1 
int getAstx_004_170_cflel(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_170_cflel(入口：t_Safe_Net_msg结构体 出口：Cleared Flight Level Aircraft 1（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_171_airid(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_171_airid(入口：t_Safe_Net_msg结构体 出口：Aircraft Identifier 2) 成功返回0,失败返回-1 
int getAstx_004_171_m3ac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_m3ac(入口：t_Safe_Net_msg结构体) 成功返回Mode 3/A Code Aircraft 2,失败返回-1 
int getAstx_004_171_lon(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_lon(入口：t_Safe_Net_msg结构体 出口：Conflict Longitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_171_lat(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_lat(入口：t_Safe_Net_msg结构体 出口：Conflict Latitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_171_alt(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_alt(入口：t_Safe_Net_msg结构体 出口：Conflict Altitude in WGS - 84) 成功返回0,失败返回-1 
int getAstx_004_171_x(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_x(入口：t_Safe_Net_msg结构体 出口：X-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_171_y(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_y(入口：t_Safe_Net_msg结构体 出口：Y-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_171_z(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_z(入口：t_Safe_Net_msg结构体 出口：Z-Position of Conflict) 成功返回0,失败返回-1 
int getAstx_004_171_tota(t_Safe_Net_msg,char         *);//从t_Rtgt结构体中取出004_171_tota(入口：t_Safe_Net_msg结构体 出口：TIME TO THRESHOLD) 成功返回0,失败返回-1 
int getAstx_004_171_dota(t_Safe_Net_msg,double         *);//从t_Rtgt结构体中取出004_171_dota(入口：t_Safe_Net_msg结构体 出口：DISTANCE TO THRESHOLD) 成功返回0,失败返回-1 
int getAstx_004_171_gat(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_gat(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's GAT),失败返回-1 
int getAstx_004_171_fr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_fr(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's FR),失败返回-1 
int getAstx_004_171_rvsm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_rvsm(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's RVSM),失败返回-1 
int getAstx_004_171_hpr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_hpr(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's HPR,失败返回-1 
int getAstx_004_171_cdm(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_cdm(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's CDM,失败返回-1 
int getAstx_004_171_pri(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_pri(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's PRI,失败返回-1 
int getAstx_004_171_gv(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_gv(入口：t_Safe_Net_msg结构体) 成功返回Aircraft Characteristics Aircraft 2's GV,失败返回-1 
int getAstx_004_171_msid(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_171_msid(入口：t_Safe_Net_msg结构体 出口：Mode-S Identifier Aircraft 2(最长8位)) 成功返回0,失败返回-1 
int getAstx_004_171_fpnum(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_fpnum(入口：t_Safe_Net_msg结构体) 成功返回Flight Plan Number Aircraft 2（0 to 99999999）,失败返回-1 
int getAstx_004_171_cflel(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_171_cflel(入口：t_Safe_Net_msg结构体 出口：Cleared Flight Level Aircraft 2（unit:meters）) 成功返回0,失败返回-1 
int getAstx_004_172_co(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_co(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S CO,失败返回-1 (826 I004/170)
int getAstx_004_172_sp(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_171_cflel(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S SP,失败返回-1 (826 I004/170)
int getAstx_004_172_m(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_m(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S M,失败返回-1 (826 I004/170)
int getAstx_004_172_d(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_d(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S D,失败返回-1 (826 I004/170)
int getAstx_004_172_l(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_l(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S L,失败返回-1 (826 I004/170)
int getAstx_004_172_h(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_h(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S H（航迹处于交出状态）,失败返回-1 (826 I004/170)
int getAstx_004_172_arr(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_arr(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S ARR,失败返回-1 (826 I004/170)
int getAstx_004_172_dep(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_dep(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S DEP,失败返回-1 (826 I004/170)
int getAstx_004_172_c(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_c(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S C,失败返回-1 (826 I004/170)
int getAstx_004_172_hh(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_hh(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S H(最低安全警告),失败返回-1 (826 I004/170)
int getAstx_004_172_r(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_r(入口：t_Safe_Net_msg结构体) 成功返TRACK STATUS'S R,失败返回-1 (826 I004/170)
int getAstx_004_172_k(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_k(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S K,失败返回-1 (826 I004/170)
int getAstx_004_172_a(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_a(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S A,失败返回-1 (826 I004/170)
int getAstx_004_172_b(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_b(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S B,失败返回-1 (826 I004/170)
int getAstx_004_172_ac(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_ac(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S AC,失败返回-1 (826 I004/170)
int getAstx_004_172_st(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_172_st(入口：t_Safe_Net_msg结构体) 成功返回TRACK STATUS'S ST,失败返回-1 (826 I004/170)
int getAstx_004_180_ctrl(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_180_ctrl(入口：t_Safe_Net_msg结构体 出口：Control authority) 成功返回0,失败返回-1 (826 I004/180)
int getAstx_004_181_aport(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_181_aport(入口：t_Safe_Net_msg结构体 出口：Arr Airport code) 成功返回0,失败返回-1 (826 I004/181)
int getAstx_004_182_wake(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_182_wake(入口：t_Safe_Net_msg结构体) 成功返回Wake turbulence,失败返回-1 (826 I004/182)
int getAstx_004_200_gspd(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_200_gspd(入口：t_Safe_Net_msg结构体 出口：ground speed（unit:meters/sec）) 成功返回0,失败返回-1 (826 I004/200)
int getAstx_004_200_head(t_Safe_Net_msg,double *);//从t_Rtgt结构体中取出004_200_head(入口：t_Safe_Net_msg结构体 出口：heading（unit:degree) 成功返回0,失败返回-1 (826 I004/200)
int getAstx_004_210_qualy(t_Safe_Net_msg);//从t_Rtgt结构体中取出004_210_qualy(入口：t_Safe_Net_msg结构体) 成功返回Track qualy,失败返回-1 (826 I004/210)
int getAstx_004_240_callsign(t_Safe_Net_msg,char *);//从t_Rtgt结构体中取出004_240_callsign(入口：t_Safe_Net_msg结构体 出口：call sign) 成功返回0,失败返回-1 (826 I004/240)
//for asterix cat004 end for v1.9
//for asterix cat071 start 
int getAstx_021_010_ptcd(t_Adsb_Plus msg);
int getAstx_021_010_ptcd(t_Adsb_Plus msg);


//for asterix cat071 end
//for tj RD-2 start
int paraTjDevMsg(char *,tj_Dev_info *);//解析特金RD2设备状态报文（入口：msg,出口:tj_Dev_info *）成功返回0，否则负数
int paraTjTargetMsg(char *,tj_Target_info *);//解析特金RD2目标状态报文（入口：msg,出口:tj_Target_info *）成功返回0，否则负数
//for tj RD-2 end

//for EXD26 start
int paraExdTargetMsg(char *,exd_Target_info *);//解析EXD26的ADSB报文（入口：msg,出口:exd_Target_info *）成功返回0，否则负数
//for EXD26 end

//for zlog start
zlog_category_t *initdkLog(char *);//初始化日志
//void dkLog(char *,...);//写日志
void freedkLog();//释放资源
//for zlog end

//for MQTT start
struct mosquitto *MQTTpubConnect(char *,char *,char *,char *);//发布方连接MQTTT（入口：broker_host,broker_port,user,pswd）成功返回struct mosquitto指针，失败返回为null
int MQTTpublish(struct mosquitto *,char *,char *,int);//通过MQTT的topic发布消息（入口：mosquitto指针，mqtopic,msg,len）成功返回0，否则失败
char *getMQTTerrmsg(int );//获取MQTT错误信息（入口：返回码）
void MQTTfree(struct mosquitto *);//释放MQTT资源（入口：mosquitto指针）
//for MQTT end

int appendFile(char *,char *,int );//追加文件内容的函数（入口：filename,buff,buff's len）成功返回写入的字符个数，小于0失败
int writeFile(char *,char *,int );//新建文件内容的函数（入口：filename,buff,buff's len）成功返回写入的字符个数，小于0失败

//for gdal start
int pix2coord(double *,int ,int ,double *,double *);//将tif文件中的像素转换成geos's coord(入口：form[6]转换参数6要素，x像素值,y像素值 出口：经度坐标 纬度坐标)
int coord2pix(double *,double ,double ,int *,int *);//将tif文件中的geos's coord转换成像素(入口：form[6]转换参数6要素，经度坐标 纬度坐标 出口：x像素值,y像素值)
double dist2(Point3D , Point3D );//计算两个三维点的平方距离（不是真实距离）（入口，第一个点的三维坐标，第二个点的三维坐标）成功返回两点间平方距离
float get_elevation(GDALRasterBandH , double *, double , double );//获取对应坐标的高程值（入口：GDALRasterBandH句柄，仿射变换参数，经度，纬度）返回对应的高度
//for gdal end
//for wgs84 convert UTM start
int initUTM(PJ_CONTEXT **,PJ **);//WGS84转UTM初始化函数（出口：PJ_CONTEXT **ctx,PJ **Pcvt）成功返回0,否则失败
int wgs2UTM(PJ *,double ,double ,double ,double *,double *,double *);//将WGS84坐标转换成UTM米制坐标（入口：PJ *P,lon,lat,alt 出口:x,y,z）成功返回0,否则失败
int initWGS(PJ_CONTEXT **,PJ **);//UTM转WGS84初始化函数（出口：PJ_CONTEXT **ctx,PJ **Pcvt）成功返回0,否则失败
int utm2WGS(PJ *,double ,double ,double ,double *,double *,double *);//将UTM坐标转换成WGS84米制坐标（入口：PJ *P,x,y,z 出口:lon,lat,alt）成功返回0,否则失败
//for wgs84 convert UTM end
//for redis connect pool start
int initRedisConnpool(redis_pool *,int);//初始化redis的连接池（入口：池名称，连接数）成功返回0，否则失败
int getRedisConn(redis_pool *);//从redis连接池中获取有效连接（入口：池名称）成功返回对应连接的下标，负数失败
int putRedisConn(redis_pool *,int);//将redis连接还回池中（入口：池名称，连接对应的下标）成功返回0，否则失败
void freeRedisConnpool(redis_pool *);//释放redis连接池（入口：池名称）
//for redis connect pool stop
//for create shap start
GDALDatasetH initWriteShapfile(char *);//初始化一个新shap文件（入口：shap文件名）返回GDALDatasetH，失败返回NULL
OGRLayerH createShaplayer(GDALDatasetH,char *,int,OGRwkbGeometryType );//创建shap文件的layer(入口：GDALDatasetH，layer名称,epsg，OGRwkbGeometryType)，成功返回OGRLayerH，失败返回NULL
int addField(OGRLayerH ,char *,OGRFieldType ,int ,int );//给生成的shap文件增加field（入口：OGRLayerH，field名称，OGRFieldType，字符长度（field值的长度），精度），成功返回0，否则失败
int addPointShap(OGRLayerH ,double *,double *,double *,int,double );//给shap文件的layer增加point对象（入口：OGRLayerH，x坐标数组，y坐标数组，z坐标数组，点数，fieldval值）成功返回0，否则失败
int addLineShap(OGRLayerH ,double *,double *,double *,int,double );//给shap文件的layer增加line对象（入口：OGRLayerH，x坐标数组，y坐标数组，z坐标数组，点数，fieldval值）成功返回0，否则失败
int addPolygonShap(OGRLayerH ,double *,double *,double *,int,double);//给shap文件的layer增加polygon对象（入口：OGRLayerH，x坐标数组，y坐标数组，z坐标数组，点数，fieldval值）成功返回0，否则失败
GDALDatasetH initReadShapfile(char *);//初始化读取shap文件（入口：shap文件名）返回GDALDatasetH，失败返回NULL
int getShapLayercnt(GDALDatasetH);//获取shap文件句柄的layer数量（入口：GDALDatasetH），成功返回layer数量，小于1则失败
OGRLayerH getShapLayer(GDALDatasetH,int);//获取shap文件句柄中指定的layer（入口：GDALDatasetH，layer的下标（0开始）），成功返回laye，失败返回null
char *getShapLayerName(OGRLayerH);//获取shap文件句柄中指定的layer名称（入口：OGRLayerH），成功返回layer名称，失败返回NULL
char *getShapLayerSpatialRef(OGRLayerH);//获取shap文件句柄中指定的layer的参考坐标（入口：OGRLayerH），成功返回参考坐标的名称，失败返回NULL
char *getGeomType(OGRLayerH);//获取shap文件中指定layer的几何类型（入口：OGRLayerH），成功返回几何名称，失败返回null
int getShapLayerFeaturecnt(OGRLayerH);//获取shap文件中指定layer的feature数量（入口：OGRLayerH），成功返回feature数量，小于1返回失败
OGRFeatureH getShapLayerFeature(OGRLayerH,int);//获取shap文件中指定layer的指定下标的feature（入口：OGRLayerH,int），成功返回指定下标的feature，失败返回NULL
OGRGeometryH getShapLayerFeatureGeom(OGRFeatureH);//获取shap文件中feature内的几何（入口：OGRFeatureH），成功返回OGRGeometryH，失败返回null
int getShapLayerFeatureGeomCoordDim(OGRGeometryH);//获取shap文件中几何的坐标维度（入口：OGRGeometryH），成功返回坐标维度，小于0失败
OGRwkbGeometryType getShapLayerFeatureGeomType(OGRGeometryH);//获取shap文件中feature内的几何的类型（入口：OGRGeometryH），成功返回OGRwkbGeometryType，失败返回-1
int getShapLayerFeatureSubGeomcnt(OGRGeometryH);//获取shap文件中feature内的几何下子几何的数量（入口：OGRGeometryH），成功返回子OGRGeometryH的数量 ，失败负数
OGRGeometryH getShapLayerFeatureSubGeom(OGRGeometryH,int);//获取shap文件中feature内的几何下指定下标的子几何（入口：OGRGeometryH，int(子几何的下标)），成功返回子OGRGeometryH ，失败返回NULL
int getShapLayerFeatureSubGeomPointNum(OGRGeometryH);//获取shap文件中子几何的点数（入口：OGRGeometryH），成功返回子OGRGeometryH的点数，失败返回负数
int getShapLayerFeatureSubGeom2DCoords(OGRGeometryH,int,double *,double *);//获取2维几何的坐标（入口：OGRGeometryH ,总点数 出口：X数组，Y数组），成功返回0，否则失败
int getShapLayerFeatureSubGeom3DCoords(OGRGeometryH,int,double *,double *,double *);//获取3维几何的坐标（入口：OGRGeometryH,总点数 出口：X数组，Y数组，Z数组），成功返回0，否则失败
int getShapLayerFeatureSubGeom4DCoords(OGRGeometryH,int,double *,double *,double *,double *);//获取4维几何的坐标（入口：OGRGeometryH ,总点数 出口：X数组，Y数组，Z数组,M数组），成功返回0，否则失败
char *getShapLayerFeatureSubGeomWKT(OGRGeometryH);//获取几何的WKT字符串（入口：OGRGeometryH ），成功返回WKT，失败返回NULL
void freeGeometry(OGRGeometryH);//释放feature中的Geometry
void freeFeature(OGRFeatureH);//释放layer中的feature中
void freeShapfile(GDALDatasetH);//释放shap文件的GDALDatasetH
//for create shap end
//for KML parse start
#define MAX_KML_COORDS 10000    // KML最大坐标点数
#define MAX_KML_GEOMS 100       // KML最大几何对象数
#define MAX_KML_RINGS 10        // KML最大环数（多边形的外环+内环）

// KML坐标结构体
typedef struct {
    double x;
    double y;
} KMLCoord2D;

// KML环结构体（用于多边形）
typedef struct {
    KMLCoord2D *coords;        // 坐标数组
    int numCoords;          // 坐标数量
} KMLRing;

// KML几何对象结构体
typedef struct {
    KMLCoord2D *coords;        // 坐标数组（点或线）
    int numCoords;          // 坐标数量
    int geomType;           // 0-点，1-线，2-面
    KMLRing *rings;            // 环数组（仅多边形使用）
    int numRings;           // 环数量（仅多边形使用）
} KMLGeometry;

int parseKMLFile(const char *filename, KMLGeometry **geoms, int *numGeoms);//解析KML文件，提取几何对象（入口：KML文件路径 出口：几何对象数组，几何对象数量）成功返回0，否则失败
int parseKMLCoordinates(const char *coordStr, KMLCoord2D **coords, int *numCoords);//解析KML坐标字符串（入口：坐标字符串 出口：坐标数组，坐标数量）成功返回0，否则失败
void freeKMLGeometries(KMLGeometry **geoms, int numGeoms);//释放KML几何对象数组（入口：几何对象数组，几何对象数量）
//for KML parse end

//for GeoJSON parse start
#define MAX_GEOJSON_GEOMS 100       // GeoJSON最大几何对象数
#define MAX_GEOJSON_COORDS 10000    // GeoJSON最大坐标点数
#define MAX_GEOJSON_RINGS 10        // GeoJSON最大环数

// GeoJSON坐标结构体（复用KMLCoord2D）
// GeoJSON环结构体（复用KMLRing）
// GeoJSON几何对象结构体（复用KMLGeometry）

int parseGeoJSONFile(const char *filename, KMLGeometry **geoms, int *numGeoms);//解析GeoJSON文件，提取几何对象（入口：GeoJSON文件路径 出口：几何对象数组，几何对象数量）成功返回0，否则失败
GEOSGeometry* createGEOSGeometryFromGeoJSON(GEOSContextHandle_t ctx, cJSON *jsonGeom);//根据GeoJSON几何对象创建GEOS几何对象（入口：GEOS上下文句柄，GeoJSON几何对象）成功返回GEOSGeometry*，否则NULL
void freeGeoJSONGeometries(KMLGeometry **geoms, int numGeoms);//释放GeoJSON几何对象数组（入口：几何对象数组，几何对象数量）
//for GeoJSON parse end
//for postgresql start
PGconn *initPgConn();//根据DBCOMMCFG变量连接pg数据库，成功返回连接句柄，否则NULL
void freePgConn(PGconn *);//释放pg数据库连接句柄
//for postgresql end

//for UAV REMOTE ID START
t_UAV_Remote_id *initRemoteId();//初始化报文结构体指针（返回t_UAV_Remote_id结构体指针）
int parsMsgCat(uint8_t *buffer,uint8_t pos);//校验报文类型（入口：报文，报文长度）返回报文类型
char *parsMsgVer(uint8_t *buffer,uint8_t pos);//校验报文类型（入口：报文，报文长度）返回报文版本
int parsMsgLen(uint8_t *buffer,uint8_t pos);//校验报文长度（入口：报文，报文长度）返回报文长度校验结果，成功返回0，否则失败
int parsFSPEC(uint8_t *buffer,uint8_t pos,uint8_t *fspec_buffer);//解析数据标识区（入口：报文，报文偏移 出口:报文标识区）成功返回FSPEC字符个数，负数失败
int parsMsg(uint8_t *buffer,uint8_t pos,t_UAV_Remote_id *);//解析报文（入口：报文，报文长度,报文标识区 出口:报文结构体）成功返回0，否则失败
int parsMsgBody(uint8_t *buffer,uint8_t pos,t_UAV_Remote_id *);//解析报文体数据区（入口：报文，报文偏移 出口:报文结构体）成功返回0，否则失败
int parsRid(uint8_t *buffer,uint8_t pos,t_Remote_ID);//解析报文（入口：报文，报文偏移 出口:rid（20））成功返回0，否则失败
int parsReal_name_mark(uint8_t *buffer,uint8_t pos,t_Real_Name_Mark);//解析报文（入口：报文，报文偏移 出口:real_name_mark（8位））成功返回0，否则失败
int parsOper_category(uint8_t *buffer,uint8_t pos,t_Uav_Oper_Category);//解析报文（入口：报文，报文偏移 出口:oper_category(1位)）成功返回0，否则失败
int parsUav_category(uint8_t *buffer,uint8_t pos,t_Uav_Category);//解析报文（入口：报文，报文偏移 出口:uav_category(1位)）成功返回0，否则失败
int parsRps_location_type(uint8_t *buffer,uint8_t pos,t_Rps_Location_Type);//解析报文（入口：报文，报文偏移 出口:rps_location_type(1位)）成功返回0，否则失败
int parsRps_coord_position(uint8_t *buffer,uint8_t pos,t_Coord_Position);//解析报文（入口：报文，报文偏移 出口:t_Coord_Position）成功返回0，否则失败
int parsRps_altitude(uint8_t *buffer,uint8_t pos,t_Geom_Altitude);//解析报文（入口：报文，报文偏移 出口:t_Geometric_Altitude）成功返回0，否则失败
int parsUav_coord_position(uint8_t *buffer,uint8_t pos,t_Coord_Position);//解析报文（入口：报文，报文偏移 出口:t_Coord_Position）成功返回0，否则失败
int parsTrack_angle(uint8_t *buffer,uint8_t pos,t_Track_Angle);//解析报文（入口：报文，报文偏移 出口:t_Track_Angle）成功返回0，否则失败
int parsGround_speed(uint8_t *buffer,uint8_t pos,t_Ground_speed);//解析报文（入口：报文，报文偏移 出口:t_Ground_speed）成功返回0，否则失败
int parsRelative_height(uint8_t *buffer,uint8_t pos,t_Relative_Height);//解析报文（入口：报文，报文偏移 出口:t_Relative_Height）成功返回0，否则失败
int parsVertical_speed(uint8_t *buffer,uint8_t pos,t_Vertical_Speed);//解析报文（入口：报文，报文偏移 出口:t_Vertical_Speed）成功返回0，否则失败
int parsGround_height(uint8_t *buffer,uint8_t pos,t_Geom_Altitude);//解析报文（入口：报文，报文偏移 出口:t_Geometric_Altitude）成功返回0，否则失败
int parsPressure_altitude(uint8_t *buffer,uint8_t pos,t_Pressure_Altitude);//解析报文（入口：报文，报文偏移 出口:t_Pressure_Altitude）成功返回0，否则失败
int parsUav_oper_status(uint8_t *buffer,uint8_t pos,t_UAV_Operational_Status);//解析报文（入口：报文，报文偏移 出口:t_UAV_Operational_Status）成功返回0，否则失败
int parsCoord_sys_type(uint8_t *buffer,uint8_t pos,t_Coordinate_System_Type);//解析报文（入口：报文，报文偏移 出口:t_Coordinate_System_Type）成功返回0，否则失败
int parsHorizontal_accuracy(uint8_t *buffer,uint8_t pos,t_Horizontal_Accuracy);//解析报文（入口：报文，报文偏移 出口:t_Horizontal_Accuracy）成功返回0，否则失败
int parsVertical_accuracy(uint8_t *buffer,uint8_t pos,t_Vertical_Accuracy);//解析报文（入口：报文，报文偏移 出口:t_Vertical_Accuracy）成功返回0，否则失败
int parsSpeed_accuracy(uint8_t *buffer,uint8_t pos,t_Speed_Accuracy);//解析报文（入口：报文，报文偏移 出口:t_Speed_Accuracy）成功返回0，否则失败
int parsTime_stamp(uint8_t *buffer,uint8_t pos,t_Time_Stamp);//解析报文（入口：报文，报文偏移 出口:t_Time_Stamp）成功返回0，否则失败
int parsTimestamp_accuracy(uint8_t *buffer,uint8_t pos,t_Timestamp_Accuracy);//解析报文（入口：报文，报文偏移 出口:t_Timestamp_Accuracy）成功返回 0，否则失败
//for UAV REMOTE ID END

// 表情识别枚举（7 种基本表情）
typedef enum {
    FER_ANGRY = 0,      // 愤怒
    FER_DISGUST = 1,    // 厌恶
    FER_FEAR = 2,       // 恐惧
    FER_HAPPY = 3,      // 快乐
    FER_SAD = 4,        // 悲伤
    FER_SURPRISE = 5,   // 惊讶
    FER_NEUTRAL = 6,    // 中性/平静
    FER_UNKNOWN = -1    // 未知/错误
} fer_expression_type_t;

// 表情名称表（英文）
extern const char* EXPRESSION_NAMES[];
// 表情名称表（中文）
extern const char* EXPRESSION_NAMES_CN[];

// 获取表情英文名称
const char* get_expression_name_by_id(int expr_id);
// 获取表情中文名称
const char* get_expression_name_cn_by_id(int expr_id);

/* ========================================
   公共工具函数 - pub_* 系列
   注意：日志函数统一使用 zLog()
   ======================================== */

double pub_get_time_ms(void);

int pub_file_exists(const char* path);
long pub_file_size(const char* path);

char* pub_read_file_text(const char* path);
int pub_write_file_text(const char* path, const char* text);

int pub_create_directory(const char* path);

char* pub_basename(const char* path);
char* pub_dirname(const char* path);

void pub_replace_extension(char* output, size_t output_size,
                           const char* path, const char* new_ext);

int pub_parse_key_value(const char* str, char* key, size_t key_size,
                        char* value, size_t value_size);

int pub_string_to_int(const char* str, int default_val);
double pub_string_to_double(const char* str, double default_val);

void pub_trim(char* str);

int pub_split_string(const char* str, char delimiter, char** tokens, int max_tokens);
void pub_free_tokens(char** tokens, int count);
