/*
 * adsb_types.h - ADS-B / ASTERIX 监视数据相关类型定义
 *
 * 原 zcgeos 依赖 zcsddl 库（inc/common.h、inc/basics.h、src/utils.c）提供
 * 这些类型与工具函数。zcsddl 已拆分为独立库，libpub.so 不再链接 zcsddl，
 * 故将 pub.h/pub.c 中 asterix/adsb 解析接口用到的类型定义（依赖闭包，
 * 共 136 个）、全局缓冲区声明及字节组装/时间文本工具函数整体搬运至本文件。
 * 内容取自 zcsddl（2026-09-21 快照），类型按原文件顺序排列。
 */
#ifndef PUB_ADSB_TYPES_H
#define PUB_ADSB_TYPES_H

#include <stdio.h>
#include <string.h>

/* 基础类型（与 pub.h 中 PUB_BASIC_TYPES_H 相同，防止单独包含时缺失） */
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

/* 时间与三态值（原 zcsddl inc/basics.h） */
typedef double t_Secs;
typedef enum
{
    e_is_undefined = 0,
    e_is_false = 1,
    e_is_true = 2
} t_Tres;

/* 长度/换算宏（原 zcsddl inc/basics.h） */
#define M_ACAS_RESOLUTION_ADVISORY_LENGTH 7
#define M_AIRCRAFT_IDENTIFICATION_LENGTH 8
#define M_BDS_REGISTER_LENGTH 7
#define M_MAX_BDS_REGISTERS 12
#define M_MAX_NUMBER_OF_WEC 20
#define M_MILLISECONDS_PER_DAY 86400000
#define M_FT2MTR   0.3048

/* ------- 字节组装工具（原 zcsddl src/utils.c，static inline 供各编译单元使用） ------- */
static inline t_Si16 make_si16 (t_Byte high_byte, t_Byte low_byte)
{
    t_Si16 s;
    t_Ui16 u;
    u = (t_Ui16) high_byte;
    u <<= 8;
    u |= (t_Ui16) low_byte;
    s = (t_Si16) u;
    return s;
}

static inline t_Ui16 make_ui16 (t_Byte high_byte, t_Byte low_byte)
{
    t_Ui16 u;
    u = (t_Ui16) high_byte;
    u <<= 8;
    u |= (t_Ui16) low_byte;
    return u;
}

static inline t_Si32 make_si32 (t_Byte high_byte, t_Byte b2, t_Byte b3, t_Byte b4)
{
    t_Si32 u;
    u = (t_Si32) high_byte;
    u <<= 8;
    u |= (t_Si32) b2;
    u <<= 8;
    u |= (t_Si32) b3;
    u <<= 8;
    u |= (t_Si32) b4;
    return u;
}

static inline t_Ui32 make_ui32 (t_Byte high_byte, t_Byte b2, t_Byte b3, t_Byte b4)
{
    t_Ui32 u;
    u = (t_Ui32) high_byte;
    u <<= 8;
    u |= (t_Ui32) b2;
    u <<= 8;
    u |= (t_Ui32) b3;
    u <<= 8;
    u |= (t_Ui32) b4;
    return u;
}

static inline t_Ui64 make_ui64 (t_Byte high_byte, t_Byte b2, t_Byte b3, t_Byte b4, t_Byte b5, t_Byte b6, t_Byte b7, t_Byte b8)
{
    t_Ui64 u;
    u = (t_Ui64) high_byte;
    u <<= 8;
    u |= (t_Ui64) b2;
    u <<= 8;
    u |= (t_Ui64) b3;
    u <<= 8;
    u |= (t_Ui64) b4;
    u <<= 8;
    u |= (t_Ui64) b5;
    u <<= 8;
    u |= (t_Ui64) b6;
    u <<= 8;
    u |= (t_Ui64) b7;
    u <<= 8;
    u |= (t_Ui64) b8;
    return u;
}

static inline char * utc_text (t_Secs utc_time)
{
    int h, m, ms, s;
    t_Ui32 t;
    static char txt[21];

    memset (txt, 0, 21);
    t = (t_Ui32) (1000.0 * utc_time + 0.5);
    if (t > M_MILLISECONDS_PER_DAY)
    {
        t = t % M_MILLISECONDS_PER_DAY;
    }
    ms = (int) (t % 1000);
    t = t / 1000;
    s = (int) (t % 60);
    t = t / 60;
    m = (int) (t % 60);
    t = t / 60;
    h = (int) (t % 24);
    sprintf (txt, "%02d:%02d:%02d.%03d", h, m, s, ms);
    return txt;
}

/* ------- 以下类型取自 zcsddl inc/common.h，按原文件顺序排列 ------- */
typedef enum
{
    e_target_address_undefined = 0,
    /* Undefined or unknown target address type */
    e_target_address_non_unique,
    /* Non unique address */
    e_target_address_icao_24_bit,
    /* 24-bit ICAO address */
    e_target_address_surface_vehicle,
    /* Surface vehicle address */
    e_target_address_anonymous
    /* Anonymous address */
} t_Target_Address_Enum_Type;
typedef struct
{
    t_Bool present;
    /* ACAS resolution advisory report present */
    t_Byte value[M_ACAS_RESOLUTION_ADVISORY_LENGTH];
    /* Currently active resolution advisory, if any */
    /* Comm-B message data of BDS register 3,0 */
} t_ACAS_Resolution_Advisory_Report;
typedef struct
{
    t_Bool present;
    /* Aircraft address present */
    t_Ui32 value;
    /* Aircraft address */

} t_Aircraft_Address;
typedef struct
{
    t_Bool present;
    /* Aircraft identification present */
    t_Bool sti_present;
    /* Source of target identification present */
    char value_idt[M_AIRCRAFT_IDENTIFICATION_LENGTH + 1];
    /* Aircraft identification */
    t_Byte value_sti;
    /* Source of target identification */

} t_Aircraft_Identification;
typedef struct
{
    t_Bool present;
    /* Aircraft operational status present */
    t_Bool value_arv;
    /* Air-referenced velocity report capability */
    t_Bool value_cdti;
    /* Cockpit display of traffic information (airborne) */
    t_Bool value_ra;
    /* TCAS resolution advisory active */
    t_Bool value_sa;
    /* Single antenna */
    t_Byte value_tc;
    /* Target change report capability */
    t_Byte value_tcas;
    /* TCAS system status */
    t_Bool value_ts;
    /* Target state report capability */
} t_Aircraft_Operational_Status;
typedef struct
{
    t_Bool present;
    /* Air speed present */
    t_Real value;
    /* Air speed */
    /* In knots if value_im = 0;
   in Mach if value_im = 1 */
    t_Byte value_im;
    /* IAS or Mach */
} t_Air_Speed;
typedef struct
{
    t_Bool present;
    /* Altitude reporting capability present */
    t_Byte value;
    /* Altitude reporting capability */
    /*  0 = 25 feet
    1 = 100 feet
    2 = unknown
    3 = invalid
*/
} t_Altitude_Reporting_Capability;
typedef struct
{
    t_Bool present;
    /* Antenna number present */
    t_Ui16 value;
    /* Antenna number */
    /* 0 means: undefined or unknown */
} t_Antenna_Number;
typedef struct
{
    t_Bool present;
    /* Assumed height present */
    t_Real value;
    /* Assumed height; metres */
} t_Assumed_Height;
typedef struct
{
    t_Bool present;
    /* Azimuth difference present */
    t_Real value;
    /* Azimuth difference; radians */
} t_Azimuth_Difference;
typedef struct
{
    t_Bool present;
    /* Barometric vertical rate present */
    t_Tres range_exceeded;
    /* "Range exceeded" indicator */
    t_Real value;
    /* Barometric vertical rate; metres/second */
} t_Barometric_Vertical_Rate;
typedef struct
{
    t_Bool present;
    /* Batch number present */
    t_Byte value;
    /* Batch number */
} t_Batch_Number;
typedef struct
{
    t_Byte number;
    /* Number of BDS register */
    t_Bool present;
    /* BDS register present */
    t_Byte value[M_BDS_REGISTER_LENGTH];
    /* Value of BDS register */
} t_BDS_Register;
typedef struct
{
    t_Bool present;
    /* Callsign present */
    char value[8];
    /* Callsign */
} t_Callsign;
typedef struct
{
    t_Bool present;
    /* Communications/ACAS capability present */
    t_Byte value_com;
    /* Communications/ACAS capability */
    /* 0 = no communications capability
   1 = Comm. A and Comm. B capability
   2 = Comm. A, Comm. B and Uplink ELM
   3 = Comm. A, Comm. B, Uplink ELM and Downlink ELM
   4 = level 5 transponder capability
   5 to 7 = not assigned
*/
} t_Communications_Capability;
typedef struct
{
    t_Bool present;
    /* Computed acceleration present */
    t_Real value_ax;
    /* Computed x component; metres/second**2 */
    t_Real value_ay;
    /* Computed y component; metres/second**2 */
} t_Computed_Acceleration;
typedef struct
{
    t_Bool present;
    /* Computed altitude present */
    t_Byte source;
    /* Source of computed track altitude */
    /* 0 ... 3D height
   1 ... triangulated height
   2 ... height derived from coverage
   3 ... assumed height

   4 ... no source
   5 ... GNSS
   6 ... 3D radar
   7 ... triangulation
   8 ... height from coverage
   9 ... speed look-up table
   10 ... default height
   11 ... multilateration
*/
    t_Real value;
    /* Computed altitude; metres */
} t_Computed_Altitude;
typedef struct
{
    t_Bool present;
    /* Computed position present */
    t_Real value_x;
    /* Computed x coordinate; metres */
    t_Real value_y;
    /* Computed y coordinate; metres */
} t_Computed_Position;
typedef struct
{
    t_Bool present;
    /* Computed velocity present */
    t_Real value_vx;
    /* Computed x component; metres/second */
    t_Real value_vy;
    /* Computed y component; metres/second */
} t_Computed_Velocity;
typedef struct
{
    t_Bool present;
    /* Confidence level present */
    t_Byte value;
    /* Confidence level */
} t_Confidence_Level;
typedef struct
{
    t_Bool acs_present;
    /* Age of DAP "ACAS Resolution Advisory Report" present */
    t_Bool bps_present;
    /* Age of DAP "Barometric Pressure Setting" present */
    t_Bool bvr_present;
    /* Age of DAP "Barometric Vertical Rate" present */
    t_Bool com_present;
    /* Age of DAP "Communication/ACAS Capability and
   Flight Status"; seconds */
    t_Bool emc_present;
    /* Age of DAP "Emitter Category" present */
    t_Bool fss_present;
    /* Age of DAP "Final State Selected Altitude" present */
    t_Bool gal_present;
    /* Age of DAP "Geometric Altitude" present */
    t_Bool gsp_present;
    /* Age of DAP "Ground Speed" present */
    t_Bool gvr_present;
    /* Age of DAP "Geometrical Vertical Rate" present */
    t_Bool iar_present;
    /* Age of DAP "Indicated Airspeed" present */
    t_Bool ias_present;
    /* Age of DAP "Indicated Airspeed / Mach Number" present */
    t_Bool mac_present;
    /* Age of DAP "Mach Number" present */
    t_Bool mb_present;
    /* Age of DAP "Mode S MB Data" present */
    t_Bool md1_present;
    /* Age of last SSR mode 1 code present */
    t_Bool md2_present;
    /* Age of last SSR mode 2 code present */
    t_Bool md4_present;
    /* Age of last SSR mode 4 code present */
    t_Bool md5_present;
    /* Age of last SSR mode 5 code present */
    t_Bool mda_present;
    /* Age of last SSR mode 3/A code present */
    t_Bool met_present;
    /* Age of DAP "Meteorological Data" present */
    t_Bool mfl_present;
    /* Age of last valid and credible flight level present */
    t_Bool mhg_present;
    /* Age of DAP "Magnetic Heading" present */
    t_Bool pos_present;
    /* Age of DAP "Position" present */
    t_Bool present;
    /* Data ages present */
    t_Bool pun_present;
    /* Age of DAP "Position Uncertainty" present */
    t_Bool ran_present;
    /* Age of DAP "Roll Angle" present */
    t_Bool sab_present;
    /* Age of DAP "Status Reported by ADS-B" present */
    t_Bool sal_present;
    /* Age of DAP "Selected Altitude" present */
    t_Bool tan_present;
    /* Age of DAP "Track Angle" present */
    t_Bool tar_present;
    /* Age of DAP "Track Angle Rate" present */
    t_Bool tas_present;
    /* Age of DAP "True Airspeed" present */
    t_Bool tid_present;
    /* Age of DAP "Trajectory Intent" present */
    t_Real value_acs;
    /* Age of DAP "ACAS Resolution Advisory Report"; seconds */
    t_Real value_bps;
    /* Age of DAP "Barometric Pressure Setting"; seconds */
    t_Real value_bvr;
    /* Age of DAP "Barometric Vertical Rate"; seconds */
    t_Real value_com;
    /* Age of DAP "Communication/ACAS Capability and
   Flight Status"; seconds */
    t_Real value_emc;
    /* Age of DAP "Emitter Category"; seconds */
    t_Real value_fss;
    /* Age of DAP "Final State Selected Altitude"; seconds */
    t_Real value_gal;
    /* Age of DAP "Geometric Altitude"; seconds */
    t_Real value_gsp;
    /* Age of DAP "Ground Speed"; seconds */
    t_Real value_gvr;
    /* Age of DAP "Geometrical Vertical Rate"; seconds */
    t_Real value_iar;
    /* Age of DAP "Indicated Airspeed"; seconds */
    t_Real value_ias;
    /* Age of DAP "Indicated Airspeed / Mach Number"; seconds */
    t_Real value_mac;
    /* Age of DAP "Mach Number"; seconds */
    t_Real value_mb;
    /* Age of DAP "Mode S MB Data"; seconds */
    t_Real value_md1;
    /* Age of last valid and credible SSR mode 1 code used
   to update the track; seconds */
    t_Real value_md2;
    /* Age of last valid and credible SSR mode 2 code used
   to update the track; seconds */
    t_Real value_md4;
    /* Age of last valid and credible SSR mode 4 code used
   to update the track; seconds */
    t_Real value_md5;
    /* Age of last valid and credible SSR mode 5 code used
   to update the track; seconds */
    t_Real value_mda;
    /* Age of last valid and credible SSR mode 3/A code used
   to update the track; seconds */
    t_Real value_met;
    /* Age of DAP "Meteorological Data"; seconds */
    t_Real value_mfl;
    /* Age of last valid and credible SSR mode C code or
   barometric altitude from ADS-B used to update the
   track; seconds */
    t_Real value_mhg;
    /* Age of DAP "Magnetic Heading"; seconds */
    t_Real value_pos;
    /* Age of DAP "Position"; seconds */
    t_Real value_pun;
    /* Age of DAP "Position Uncertianty"; seconds */
    t_Real value_ran;
    /* Age of DAP "Roll Angle"; seconds */
    t_Real value_sab;
    /* Age of DAP "Status Reported by ADS-B"; seconds */
    t_Real value_sal;
    /* Age of DAP "Selected Altitude"; seconds */
    t_Real value_tan;
    /* Age of DAP "Track Angle"; seconds */
    t_Real value_tar;
    /* Age of DAP "Track Angle Rate"; seconds */
    t_Real value_tas;
    /* Age of DAP "True Airspeed"; seconds */
    t_Real value_tid;
    /* Age of DAP "Trajectory Intent"; seconds */
    t_Real value_vun;
    /* Age of DAP "Velocity Uncertainty"; seconds */
    t_Bool vun_present;
    /* Age of DAP "Velocity Uncertainty" present */
} t_Data_Ages;
typedef enum
{
    e_data_format_undefined = 0,
    /* Undefined data format */
    e_data_format_asterix,
    /* ASTERIX format */
    e_data_format_zzz,
    /* Unknown data format - ignore */
    e_data_format_sentinel
    /* Sentinel - DO NOT REMOVE */
    /* MUST BE THE LAST ELEMENT */
} t_Data_Format;
typedef struct
{
    t_Bool present;
    /* Data source identifier present */
    t_Bool supplemented;
    /* Data source identifier supplemented */
    t_Ui16 value;
    /* Data source identifier (SAC/SIC) */
    t_Byte sac;
    /* Data source system area code */
    t_Byte sic;
    /* Data source system identification code */
} t_Data_Source_Identifier;
typedef struct
{
    t_Bool present;
    /* Data source identifier present */
    t_Ui32 post_code;
    /* postcode */
    t_Byte data_typ;
    /* Data source type (0-15)*/
    t_Byte dev_id;
    /* device id (0~4095) */
} t_Adsb_Plus_Data_Source_Identifier;
typedef struct
{
    t_Bool present;
    /* Aircraft Category present */
    t_Byte aircraft_cat;
    /* Aircraft Category (0-255)*/
} t_Adsb_Plus_Aircraft_Category;
typedef struct
{
    t_Bool present;
    /* Daily time precision present */
    t_Real tod_pre;
    /* Daily time precision */
} t_Adsb_Plus_Daily_time_precision;
typedef struct
{
    t_Bool present;
    /* Target report descriptor present */
    t_Byte dcr;
	/* Target report descriptor-DCR */
    t_Byte gbs;
	/* Target report descriptor-GBS */
    t_Byte sim;
	/* Target report descriptor-SIM */
    t_Byte tst;
	/* Target report descriptor-TST */
    t_Byte ras;
	/* Target report descriptor-RAS */
    t_Byte saa;
	/* Target report descriptor-SAA */
    t_Byte spi;
	/* Target report descriptor-SPI */
    t_Byte atp;
	/* Target report descriptor-ATP */
    t_Byte arc;
	/* Target report descriptor-ARC */
} t_Adsb_Plus_Target_report_descriptor;
typedef struct
{
    t_Bool present;
    /* Quality factor present */
    t_Byte ac;
	/* Quality factor-AC */
    t_Byte mn;
	/* Quality factor-MN */
    t_Byte dc;
	/* Quality factor-DC */
    t_Byte pa;
	/* Quality factor-PA */
} t_Quality_Factor;
typedef struct
{
    t_Bool present;
    /* Speed precision present */
    t_Byte value;
	/* Speed precision */
} t_Speed_Precision;
typedef struct
{
    t_Bool present;
    /* Predefined Trace present */
    t_Bool tis_present;
	/* Predefined Trace TIS present*/
    t_Bool tid_present;
	/* Predefined Trace TID present*/
	t_Byte nav;
	/* Predefined Trace NAV */
	t_Byte nvb;
	/* Predefined Trace NVB */
} t_Predefined_Trace;
typedef struct
{
    t_Bool present;
    /* Turning angle rate present */
    t_Byte ti;
    /* Turning angle rate TI */
    t_Real value;
    /* Turning angle rate; radians/second */
} t_Turning_Angle_Rate;
typedef struct
{
    t_Bool present;
    /* Target status present */
    t_Byte value;
    /* Target status */
} t_Adsb_Plus_Target_Status;
typedef struct
{
    t_Bool present;
    /* Meteorological information present */
    t_Bool ws_present;
    /* Meteorological information WS present */
    t_Bool wd_present;
    /* Meteorological information WD present */
    t_Bool tmd_present;
    /* Meteorological information TMD present */
    t_Bool trb_present;
    /* Meteorological information TRB present */
    t_Real value_ws;
    /* Meteorological information WS; meters/seconds */
    t_Real value_wd;
    /* Meteorological information WD; degree */
    t_Real value_tmd;
    /* Meteorological information TMD; Celsius */
    t_Byte value_trb;
    /* Meteorological information TRB; (0-15) */
} t_Meteorological_Information;
typedef struct
{
    int year;
    int month;
    int day;
} t_Date;
typedef struct
{
    t_Tres from_fixed_field_transponder;
    /* Target report originating from Fixed Field
   Transponder (FFT) which is also called a
   "parrot" or RABM (range and bearing monitor)
   sometimes */
    t_Tres is_radar_track;
    /* Is a radar track (not a radar plot) */
    t_Tres is_raw_plot;
    /* Is a so-called "raw" plot, i. e. rather
   unprocessed target from an early stage */
    t_Tres mode_s_all_call;
    /* Response to an SSR mode S all-call */
    t_Tres mode_s_roll_call;
    /* Response to an SSR mode S roll-call */
    t_Bool present;
    /* Detection type present */
    t_Tres reported_from_ads;
    /* Reported from an ADS-B groundstation */
    t_Tres reported_from_mds;
    /* Reported from a Mode S sensor (tracker) */
    t_Tres reported_from_mlt;
    /* Reported from a multilateration system */
    t_Tres reported_from_psr;
    /* Reported from a Primary Surveillance Radar */
    t_Tres reported_from_ssr;
    /* Reported from a Secondary Surveillance Radar */
    t_Bool sector_crossing;
    /* Sector crossing */
    t_Tres simulated;
    /* Simulated (not actual) target */
    t_Tres test_target;
    /* (Internal or external) test target */
} t_Detection_Type;
typedef struct
{
    t_Tres is_doubtful;
    /* Doppler speed is doubtful */
    t_Bool present;
    /* Doppler speed present */
    t_Real value;
    /* Doppler speed; metres/second */
} t_Doppler_Speed;
typedef struct
{
    t_Bool present;
    /* Emitter category present */
    int value;
    /* Emitter category */
    /*  0 = No ADS-B emitter category information
    1 = light aircraft
    2 = small aircraft
    3 = medium aircraft
    4 = high vortex large
    5 = heavy aircraft
    6 = highly manoeuvrable and high speed
    7 = reserved
    8 = reserved
    9 = reserved
    10 = rotocraft
    11 = glider / sailplane
    12 = lighter-than-air
    13 = unmanned aerial vehicle
    14 = space / transatmospheric vehicle
    15 = ultralight / handglider / paraglider
    16 = parachutist / skydiver
    17 = reserved
    18 = reserved
    19 = reserved
    20 = surface emergency vehicle
    21 = surface service vehicle
    22 = fixed ground or tethered obstacle
    23 = cluster obstacle
    24 = line obstacle
 */
} t_Emitter_Category;
typedef struct
{
    t_Bool present;
    /* Figure of merit present */
    t_Byte value;
    /* Figure of merit */
} t_Figure_of_Merit;
typedef struct
{
    t_Bool present;
    /* Final state selected altitude present */
    t_Real value;
    /* Altitude; metres */
    t_Byte value_ah;
    /* Altitude hold */
    t_Byte value_am;
    /* Approach mode */
    t_Si32 value_in_feet;
    /* Altitude; feet */
    t_Byte value_mv;
    /* Manage vertical mode */
} t_Final_State_Selected_Altitude;
typedef struct
{
    t_Bool present;
    /* Flight level present */
    t_Real value;
    /* Flight level; metres */
    t_Si32 value_in_feet;
    /* Flight level; feet */
} t_Flight_Level;
typedef struct
{
    t_Bool present;
    /* Flight status present */
    t_Byte value_aic;
    /* Aircraft identification capability */
    /* 0 = no, 1 = yes */
    t_Byte value_arc;
    /* Altitude reporting capability */
    /* 0 = 100 ft resolution, 1 = 25 ft resolution */
    t_Byte value_b1a;
    /* BDS 1,0 bit 16 */
    t_Byte value_b1b;
    /* BDS 1,0 bits 37 to 40 */
    t_Byte value_mssc;
    /* Mode S specific service capability */
    /* 0 = no, 1 = yes */
    t_Byte value_status;
    /* Flight status */
    /* 0 = no alert, no SPI, aircraft airborne
   1 = no alert, no SPI, aircraft on ground
   2 = alert, no SPI, aircraft airborne
   3 = alert, no SPI, aircraft on ground
   4 = alert, SPI, aircraft airborne or on ground
   5 = no alert, SPI, aircraft airborne or on ground
   6 = not assigned
   7 = information not yet extracted
*/
} t_Flight_Status;
typedef struct
{
    t_Bool present;
    /* Frame date present */
    t_Date value;
    /* Frame date */
} t_Frame_Date;
typedef struct
{
    t_Bool present;
    /* Frame time present */
    t_Secs value;
    /* Frame time (of day); seconds */
} t_Frame_Time;
typedef struct
{
    t_Bool present;
    /* Geometric altitude present */
    t_Real value;
    /* Geometric altitude; metres */
} t_Geometric_Altitude;
typedef struct
{
    t_Bool present;
    /* Geometric vertical rate present */
    t_Tres range_exceeded;
    /* "Range exceeded" indicator */
    t_Real value;
    /* Geometric vertical rate; metres/second */
} t_Geometric_Vertical_Rate;
typedef struct
{
    t_Bool present;
    /* Ground vector present */
    t_Tres range_exceeded;
    /* "Range exceeded" indication */
    t_Real value_gsp;
    /* Ground speed; metres/second */
    t_Real value_hdg;
    /* Heading; radians */
} t_Ground_Vector;
typedef struct
{
    t_Bool present;
    /* Height from 3D radar present */
    t_Tres valid;
    /* Height from 3D radar valid */
    t_Real value;
    /* Height from 3D radar; metres */
    t_Si32 value_in_feet;
    /* Height from 3D radar; feet */
} t_Height_3D;
typedef struct
{
    t_Bool present;
    /* Indicated airspeed present */
    t_Real value;
    /* Indicated airspeed; metres/second */
} t_Indicated_Airspeed;
typedef struct
{
    t_Bool present;
    /* Intermediate state selected altitude present */
    t_Real value;
    /* Altitude; metres */
    t_Si32 value_in_feet;
    /* Altitude; feet */
    t_Byte value_sas;
    /* Source availability */
    t_Byte value_src;
    /* Source */
    /* 0 = unknown, 1 = aircraft altitude (holding altitude),
   2 = FCU/MCP selected altitude, 3 = FMS selected
   altitude
*/
} t_Intermediate_State_Selected_Altitude;
typedef struct
{
    t_Bool present;
    /* Link technology indicator present */
    t_Byte value_dti;
    /* Link technology indicator DTI*/
    t_Byte value_mds;
    /* Link technology indicator MDS*/
    t_Byte value_uat;
    /* Link technology indicator UAT*/
    t_Byte value_vdl;
    /* Link technology indicator VDL*/
    t_Byte value_otr;
    /* Link technology indicator OTR*/
	t_Byte value;
	 /* Link technology indicator for CAT021*/
} t_Link_Technology;
typedef struct
{
    t_Bool present;
    /* MOPS version present */
    t_Byte value_ltt;
    /* Link technology type */
    t_Byte value_vn;
    /* Version number */
    t_Byte value_vns;
    /* Version not supported */
} t_MOPS_Version;
typedef struct
{
    t_Bool present;
    /* Mach number present */
    t_Real value;
    /* Air speed as multiple of Mach speed */
} t_Mach_Number;
typedef struct
{
    t_Bool present;
    /* Magnetic heading present */
    t_Real value;
    /* Magnetic heading; radians */
} t_Magnetic_Heading;
typedef struct
{
    t_Bool present;
    /* Mapped position present */
    t_Real value_h;
    /* Height used for mapping; metres */
    t_Real value_u;
    /* Mapped position component; metres */
    t_Real value_v;
    /* Mapped position component; metres */
} t_Mapped_Position;
typedef struct
{
    t_Bool present;
    /* Measured amplitude present */
    t_Si16 value;
    /* Measured amplitude; dBm */
} t_Measured_Amplitude;
typedef struct
{
    t_Bool present;
    /* Measured azimuth present */
    t_Real value;
    /* Measured azimuth; radians */
} t_Measured_Azimuth;
typedef struct
{
    t_Bool h3d_present;
    /* Measured 3-D height present */
    t_Bool mda_present;
    /* Last measured mode 3/A code present */
    t_Bool mdc_present;
    /* Last measured mode C code present */
    t_Bool pos_present;
    /* Measured position present */
    t_Bool present;
    /* Measured information present */
    t_Bool sid_present;
    /* Sensor identification present */
    t_Bool typ_present;
    /* Report type present */
    t_Si16 value_h3d;
    /* Measured 3-D height; 25 feet */
    t_Ui16 value_mda;
    /* Last measured mode 3/A code */
    t_Bool value_mda_garbled;
    /* Last measured mode 3/A code garbled */
    t_Bool value_mda_invalid;
    /* Last measured mode 3/A code not valid(ated) */
    t_Bool value_mda_smoothed;
    /* Last measured mode 3/A code smoothed */
    t_Si16 value_mdc;
    /* Last measured mode C code; 25 feet */
    t_Bool value_mdc_garbled;
    /* Last measured mode C code garbled */
    t_Bool value_mdc_invalid;
    /* Last measured mode C code not valid(ated) */
    t_Real value_rho;
    /* Measured distance; metres */
    t_Ui16 value_sid;
    /* Sensor identification */
    t_Real value_theta;
    /* Measured azimuth; radians */
    t_Bool value_typ_mds;
    /* Report type: Mode S detection */
    t_Bool value_typ_mds_all_call;
    /* Report type: Mode S all-call */
    t_Bool value_typ_mds_roll_call;
    /* Report type: Mode S roll-call */
    t_Bool value_typ_psr;
    /* Report type: PSR detection */
    t_Bool value_typ_rab;
    /* Report type: report from field monitor */
    t_Bool value_typ_sim;
    /* Report type: simulated target report */
    t_Bool value_typ_ssr;
    /* Report type: SSR detection */
    t_Bool value_typ_tst;
    /* Report type: test target report */
} t_Measured_Information;
typedef struct
{
    t_Bool present;
    /* Measured range present */
    t_Real value;
    /* Measured range; metres */
} t_Measured_Range;
typedef struct
{
    t_Bool present;
    /* Message amplitude present */
    t_Si16 value;
    /* Message amplitude; dBm */
} t_Message_Amplitude;
typedef struct
{
    t_Bool present;
    /* Message type present */
    t_Byte value;
    /* Message type */
} t_Message_Type;
typedef struct
{
    t_Bool present;
    /* MET information present */
    t_Bool present_tmp;
    /* Temperature present */
    t_Bool present_trb;
    /* Turbulence present */
    t_Bool present_wd;
    /* Wind direction present */
    t_Bool present_ws;
    /* Wind speed present */
    t_Real value_tmp;
    /* Temperature; °C */
    t_Byte value_trb;
    /* Turbulence */
    t_Real value_wd;
    /* Wind direction; radians */
    t_Real value_ws;
    /* Wind speed; metres/second */

} t_Met_Information;
typedef struct
{
    t_Tres is_relative;
    /* Metric height is relative to (some) aerodrome */
    t_Bool present;
    /* Metric height present */
    t_Real value;
    /* Metric height; metres */
} t_Metric_Height;
typedef struct
{
    t_Tres invalid;
    /* SSR mode 4 information invalid */
    t_Bool present;
    /* SSR mode 4 information present */
    t_Ui16 value;
    /* SSR mode 4 information */
    /*  0 ... no SSR mode 4 interrogation,
    1 ... friendly target,
    2 ... unknown target,
    3 ... no reply */
} t_Mode_4_Info;
typedef struct
{
    t_Ui16 code;
    /* SSR mode C code */
    /* This is the SSR mode C code as sent down
   by the transponder */
    t_Ui16 code_confidence;
    /* SSR mode C code confidence */
    /* Not inverted, i.e. 0=high confidence */
    t_Bool code_confidence_present;
    /* SSR mode C code confidence present */
    t_Tres code_garbled;
    /* Garbled SSR mode C code */
    t_Tres code_invalid;
    /* Invalid SSR mode C code */
    t_Bool present;
    /* SSR mode C code present */
} t_Mode_C_Code;
typedef struct
{
    t_Tres garbled;
    /* Garbled SSR mode C height */
    t_Tres height_in_error;
    /* SSR mode C height is not a valid altitude,
   i.e. it is out of (regular) bounds */
    t_Tres in_25_feet;
    /* SSR mode C height in 25 feet resolution */
    t_Tres invalid;
    /* Invalid SSR mode C height */
    t_Bool present;
    /* SSR mode C height present */
    t_Real value;
    /* SSR mode C height; metres */
    t_Si32 value_in_feet;
    /* SSR mode C height; feet */
} t_Mode_C_Height;
typedef struct
{
    t_Ui16 code;
    /* SSR mode 1, 2, or 3/A code */
    t_Ui16 code_confidence;
    /* SSR mode 1, 2, or 3/A code confidence */
    /* Not inverted, i. e. 0=high confidence */
    t_Bool code_confidence_present;
    /* SSR mode 1, 2, or 3/A code confidence present */
    t_Tres code_garbled;
    /* SSR mode 1, 2, or 3/A code garbled */
    t_Tres code_invalid;
    /* SSR mode 1, 2, or 3/A code not valid */
    t_Tres code_smoothed;
    /* SSR mode 1, 2, or 3/A code smoothed */
    t_Bool present;
    /* SSR mode 1, 2, or 3/A information present */
    t_Ui16 replies;
    /* Number of SSR mode 1, 2, or 3/A replies */
} t_Mode_Info;
typedef struct
{
    t_Bool present;
    /* SSR mode S flags present */
    t_Byte value_aic;
    /* AIC */
    t_Byte value_arc;
    /* ARC (0 = 100 feet, 1 = 25 feet) */
    t_Byte value_b1a;
    /* B1A */
    t_Byte value_b1b;
    /* B1B */
    t_Byte value_cc;
    /* CC */
    t_Byte value_fs;
    /* FS */
    t_Byte value_mssc;
    /* MSSC */
    t_Tres value_si;
    /* SI */
} t_Mode_S_Flags;
typedef struct
{
    int count;
    /* Number of BDS registers */
    t_Bool present;
    /* SSR mode S MB data present */
    t_BDS_Register value[M_MAX_BDS_REGISTERS];
    /* Values of downloaded BDS registers */
} t_Mode_S_MB_Data;
typedef struct
{
    t_Bool present;
    /* Partial time of day present */
    t_Ui16 value;
    /* Partial time of day; 1/128 seconds */
} t_Partial_Time_of_Day;
typedef struct
{
    t_Bool defined;
    /* Plot qualification defined */
    t_Bool parent_of_shadow;
    /* Parent of PSR shadow plot */
    t_Bool parent_of_split;
    /* Parent of split target */
    int qualification_factor;
    /* Qualification factor */
    t_Bool shadow;
    /* PSR shadow plot of CMB or mode S plot */
    t_Bool split;
    /* Split target */
    t_Bool split_pair;
    /* Split pair */
} t_Plot_Qualification;
typedef struct
{
    t_Real x;
    /* x coordinate; metres */
    t_Real y;
    /* y coordinate; metres */
    t_Real z;
    /* z coordinate; metres */
} t_Point;
typedef struct
{
    t_Bool nacp_present;
    /* NACp present */
    t_Bool nic_baro_present;
    /* NICbaro present */
    t_Bool present;
    /* Quality indicators present */
    t_Bool sil_present;
    /* SIL present */
    t_Byte value_nacp;
    /* NACp */
    t_Byte value_nic_baro;
    /* NICbaro */
    t_Byte value_nucp_or_nic;
    /* NUCp or NIC */
    t_Byte value_nucr_or_nacv;
    /* NUCr or NACv */
    t_Byte value_sil;
    /* SIL */
} t_Quality_Indicators;
typedef struct
{
    t_Bool present;
    /* Selected altitude present */
    t_Byte source;
    /* Source for selected altitude */
    /* 0=undefined, 1=aircraft, 2=MCP/FCU, 3=FMS */
    t_Si32 value;
    /* Selected altitude; feet */
    t_Tres value_alt_hold;
    /* MCP/FCU: ALT HOLD mode */
    t_Tres value_approach;
    /* MCP/FCU: APPROACH mode */
    t_Tres value_vnav;
    /* MCP/FCU: VNAV mode */
} t_Selected_Altitude;
typedef struct
{
    t_Bool present;
    /* Service status report present */
    t_Byte value;
    /* Service status report */
} t_Service_Status_Report;
typedef struct
{
    t_Bool present;
    /* Radial speed present */
    t_Real value;
    /* Radial speed; metres/second */
} t_Radial_Speed;
typedef struct
{
    t_Bool present;
    /* Range difference present */
    t_Real value;
    /* Range difference; metres */
} t_Range_Difference;
typedef struct
{
    t_Real ambiguity_range;
    /* Raw Doppler speed ambiguity range; metres/second */
    t_Bool present;
    /* Raw Doppler speed present */
    t_Ui16 transmitter_frequency;
    /* Transmitter frequency; MHz */
    t_Real value;
    /* Raw Doppler speed; metres/second */
} t_Raw_Doppler_Speed;
typedef struct
{
    t_Bool present;
    /* Received power present */
    t_Si16 value;
    /* Received power; dBm */
} t_Received_Power;
typedef struct
{
    t_Bool present;
    /* Replies count present */
    t_Ui16 value;
    /* Replies count */
} t_Replies_Count;
typedef struct
{
    t_Ui16 length;
    /* Length */
    t_Bool present;
    /* Reported track quality present */
    t_Ui16 value;
    /* Reported track quality */
    /* Encoded values are NOT standardized */
} t_Reported_Track_Quality;
typedef struct
{
    t_Bool present;
    /* Reported track quality present */
    t_Real x_value;  /*Standard Deviation on the horizontal axis of the local grid system (meters/second)*/
    t_Real y_value;  /*Standard Deviation on the vertical axis of the local grid system (meters/second)*/
    t_Real v_value;  /*Standard Deviation on the groundspeed within the local grid system (meters/second)*/
    t_Real h_value;  /*Standard Deviation on the heading within the local grid system (hence the range covered is: 0 <= sigma(H) < 22.5 degrees)*/
} t_Reported_Track_Quality48;
typedef struct
{
    t_Bool present;
    /* Longitudinal deviation present */
    t_Ui32 value;
    /* Longitudinal deviation;unit:meters */
} t_Longitudinal_Deviation;
typedef struct
{
    t_Bool present;
    /* Transversal Distance Deviation present */
    t_Real value;
    /* Transversal Distance Deviation;unit:meters */
} t_Transversal_Distance_dev;
typedef struct
{
    t_Bool present;
    /* Vertical Deviation present */
    t_Real value;
    /* Vertical Deviation;unit:meters */
} t_Vertical_Deviation;
typedef struct
{
    t_Bool present;
    /* Vertical Deviation present */
    t_Ui16 value_centre;
    /* FDPS Sector Control Identification Centre */
    t_Ui16 value_position;
    /* FDPS Sector Control Identification Position */
} t_FDPS_Sector_Control_id;
typedef struct
{
    t_Bool present;
    /* Control authority present */
    char value[8+1];
    /* Control authority */
} t_Control_authority;
typedef struct
{
    t_Bool present;
    /* Arr Airport present */
    char ap[4+1];
    /* Arr Airport */
} t_Arr_Airport;
typedef struct
{
    t_Byte attitude;
    /* Vertical attitude or trend */
    /* 0 = maintaining, 1 = climbing,
   2 = descending, 3 = invalid */
    t_Tres coasted;
    /* Coasted (extrapolated) track */
    t_Tres confirmed;
    /* Confirmed track */
    t_Tres doubtful_association;
    /* Doubtful association */
    t_Tres ghost;
    /* Ghost track */
    t_Tres horizontal_manoeuvre;
    /* Horizontal manoeuvre */
    t_Bool present;
    /* Reported track status present */
    t_Tres primary_track;
    /* Primary track */
    t_Tres secondary_track;
    /* Secondary track */
    t_Tres smoothed;
    /* Smoothed position */
    t_Tres tre;
    /* Last report for track */
} t_Reported_Track_Status;
typedef struct
{
	t_Bool present;
    /* track status present */
	t_Byte cnf;
    /* Confirmed vs. Tentative Track */
    t_Byte rad;
    /* Type of Sensor(s) maintaining Track */
    t_Byte dou;
    /* Signals level of confidence in plot to track association process */
    t_Byte mah;
    /* Manoeuvre detection in Horizontal Sense */
    t_Byte cdm;
    /* Climbing / Descending Mode */
    t_Byte tre;
    /* Signal for End_of_Track */
    t_Byte gho;
    /* Ghost vs. true target */
    t_Byte sup;
    /* Track maintained with track information from neighbouring Node B on the cluster, or network */
    t_Byte tcc;
    /* Type of plot coordinate transformation mechanism */
} t_Track_Status;
typedef struct
{
    t_Bool present;
    /* Roll angle present */
    t_Real value;
    /* Roll angle; radians */
} t_Roll_Angle;
typedef struct
{
    t_Bool present;
    /* Runlength present */
    t_Real value;
    /* Runlength; degrees */
    t_Ui16 value_in_acps;
    /* Runlength; ACPs */
} t_Runlength;
typedef struct
{
    t_Bool present;
    /* SDPS configuration and status present */
    t_Byte value_nogo;
    /* Value of operational status */
    /* 0 = operational, 1 = degraded,
   2 = not currently connected, 3 = inknown */
    t_Byte value_ovl;
    /* Value of overload status */
    /* 0 = default, 1 = overload */
    t_Byte value_pss;
    /* Value of processing system status */
    /* 0 = not applicable, 1 = SDPS-1 selected,
   2 = SDPS-2 selected, 3 = SDPS-3 selected */
    t_Byte value_tsv;
    /* Value of time source status */
    /* 0 = default, 1 = invalid time source */
} t_SDPS_Configuration_and_Status;
typedef struct
{
    t_Bool present;
    /* Selected altitude present */
    t_Si32 value;
    /* Selected altitude; feet */
    t_Byte value_sas;
    /* Source of selected altitude provided */
    t_Byte value_src;
    /* Source of selected altitude */
    /* 0 = unknown, 1 = aircraft altitude,
   2 = FCU/MCP selected altitude,
   3 = FMS selected altitude */
} t_Strk_Selected_Altitude;
typedef struct
{
    t_Bool present;
    /* Sensor number present */
    int value;
    /* Sensor number */
    /* Must be from range 1 ... MAX_NUMBER_OF_SENSORS */
} t_Sensor_Number;
typedef struct
{
    t_Bool present;
    /* Service identification present */
    t_Byte value;
    /* Service identification */
} t_Service_Identification;
typedef struct
{
    t_Bool present;
    /* Service management present */
    t_Real value_rp;
    /* Report period; seconds */
} t_Service_Management;
typedef struct
{
    t_Ui16 code;
    /* SSR mode code */
    t_Bool code_changed;
    /* SSR mode code changed */
    t_Bool code_garbled;
    /* SSR mode code garbled */
    t_Bool code_invalid;
    /* SSR mode code not valid(ated) */
    t_Bool present;
    /* SSR mode information present */
} t_Strk_Mode_Info;
typedef struct
{
    t_Bool em1_present;
    /* Extended SSR mode 1 code present */
    t_Bool ga_present;
    /* GNSS-derived altitude present */
    t_Bool pnm_present;
    /* PIN code, national origin, and mission code present */
    t_Bool pos_present;
    /* WGS-84 position present */
    t_Bool present;
    /* SSR mode 5 data present */
    t_Bool sum_present;
    /* SSR mode 5 summary present */
    t_Bool tos_present;
    /* Time offset present */
    t_Ui16 value_em1;
    /* Extended SSR mode 1 code */
    t_Si16 value_ga;
    /* GNSS-derived altitude; 25 feet */
    t_Real value_lat;
    /* WGS-84 latitude; degrees */
    t_Real value_lon;
    /* WGS-84 longitude; degrees */
    t_Byte value_mis;
    /* Mission code */
    t_Byte value_nat;
    /* National origin */
    t_Ui16 value_pin;
    /* PIN code */
    t_Byte value_res;
    /* Resolution of GNSS-derived altitude */
    t_Byte value_sum;
    /* SSR mode 5 summary */
    t_Byte value_tos;
    /* Time offset for position and altitude; 1/128 seconds */
    t_Byte value_xp;
    /* X pulse presence */
    t_Bool xp_present;
    /* X pulse presence information present */
} t_Strk_Mode5_Data;
typedef struct
{
    t_Bool present;
    /* SSR mode 5 information present */
    t_Byte value;
    /* SSR mode 5 code */
} t_Strk_Mode5_Info;
typedef struct
{
    t_Bool present;
    /* Calculated mode of flight present */
    t_Byte value_longitudinal;
    /* Longitudinal acceleration */
    /* 0 ... constant groundspeed
   1 ... intentionally increasing groundspeed
   2 ... intentionally decreasing groundspeed
   3 ... undetermined
*/
    t_Byte value_transversal;
    /* Transversal acceleration */
    /* 0 ... constant course
   1 ... intentional right turn
   2 ... intentional left turn
   3 ... undetermined
*/
    t_Byte value_vertical;
    /* Vertical rate */
    /* 0 ... level flight
   1 ... climb
   2 ... descent
   3 ... undetermined
*/
	t_Byte value_adf; //modify by 20250807 add
	/* 0 No altitude discrepancy 
	   1 Altitude discrepancy 
	*/
} t_Strk_Mode_of_Flight;
typedef struct
{
    t_Bool length_present;
    /* Length present */
    t_Bool orientation_present;
    /* Orientation present */
    t_Bool present;
    /* Target size and orientation present */
    t_Real value_length;
    /* Length of target; metres */
    t_Real value_orientation;
    /* Orientation of target; degrees */
    t_Real value_width;
    /* Width of target; metres */
    t_Bool width_present;
    /* Width present */
} t_Strk_Target_Size;
typedef struct
{
    t_Bool ads_present;
    /* Age of last ADS-C report present */
    t_Bool es_present;
    /* Age of last 1090 Extended Squitter ADS-B report
   present */
    t_Bool lop_present;
    /* Age of last magnetic loop detection present */
    t_Bool mds_present;
    /* Age of last mode S detection present */
    t_Bool mlt_present;
    /* Age of last MLT detection present */
    t_Bool present;
    /* System track update ages present */
    t_Bool psr_present;
    /* Age of last PSR detection present */
    t_Bool ssr_present;
    /* Age of last SSR detection present */
    t_Bool trk_present;
    /* Actual track age present */
    t_Bool uat_present;
    /* Age of last UAT ADS-B report present */
    t_Real value_ads;
    /* Age of last ADS-C report used to update
   this track; seconds */
    t_Real value_es;
    /* Age of last 1090 Extended Squitter ADS-B report used to
   update this track; seconds */
    t_Real value_lop;
    /* Age of last magnetic loop detection used to update
   this track; seconds */
    t_Real value_mds;
    /* Age of last mode S detection used to update
   this track; seconds */
    t_Real value_mlt;
    /* Age of last MLT detection used to update
   this track; seconds */
    t_Real value_psr;
    /* Age of last PSR detection used to update
   this track; seconds */
    t_Real value_ssr;
    /* Age of last SSR detection used to update
   this track; seconds */
    t_Real value_trk;
    /* Actual track age since first occurence; seconds */
    t_Real value_uat;
    /* Age of last UAT ADS-B report used to update
   this track; seconds */
    t_Real value_vdl;
    /* Age of last VDL Mode 4 ADS-B report used to update
   this track; seconds */
    t_Bool vdl_present;
    /* Age of last VDL Mode 4 ADS-B report present */
} t_Strk_Update_Ages;
typedef struct
{
    t_Bool present;
    /* Calculated vertical rate present */
    t_Real value;
    /* Calculated vertical rate; metres/second */
} t_Strk_Vertical_Rate;
typedef struct
{
    t_Bool present;
    /* WGS-84 position present */
    t_Real value_latitude;
    /* WGS-84 latitude; radians */
    t_Real value_longitude;
    /* WGS-84 longitude; radians */
} t_Strk_WGS84_Position;
typedef struct
{
    t_Bool present;
    /* Target address type present */
    t_Target_Address_Enum_Type value;
    /* Target address enumeration type */
} t_Target_Address_Type;
typedef struct
{
    t_Bool present;
    /* Target status present */
    t_Byte value_ps;
    /* Priority status */
    t_Byte value_ss;
    /* Surveillance status */
} t_Target_Status;
typedef struct
{
    t_Bool present;
    /* Time delay present */
    t_Secs value;
    /* Time delay; seconds */
    /* Difference between receiving and detection time */
} t_Time_Delay;
typedef struct
{
    t_Bool present;
    /* Time of day present */
    t_Secs value;
    /* Time of day; seconds */
} t_Time_of_Day;
typedef struct
{
    t_Bool present;
    /* Track angle rate present */
    t_Real value;
    /* Track angle rate; radians/second */
} t_Track_Angle_Rate;
typedef struct
{
    t_Bool present;
    /* Track number present */
    t_Ui16 value;
    /* Track number */
} t_Track_Number;
typedef struct
{
    t_Bool present;
    /* Track number present */
    t_Ui16 value;
    /* Track number */
} t_Track_Number_pair;
typedef struct
{
    t_Bool present;
    /* Alert Identifier present */
    t_Ui16 value;
    /* Alert Identifier */
} t_Alert_ident;
typedef struct
{
    t_Bool present;
    /* Alert Status present */
    t_Ui16 value;
    /* Alert Status */
} t_Alert_Status;
typedef struct
{
    t_Bool present;
    /* Wake turbulence present */
    t_Byte value;
    /* Wake turbulence */
} t_Wake_turbulence;
typedef struct
{
    t_Bool present;
    /* Track speed and heading present */
    t_Real value_spd;
    /* Track ground speed;unit:meters/sec */
    t_Real value_head;
    /* Track heading;unit:degree */
} t_Track_speed_heading;
typedef struct
{
    t_Bool present;
    /* Track quality present */
    t_Byte value_qua;
    /* Track quality */
} t_Track_quality;
typedef struct
{
	t_Bool present;
	/* Safety Net Function & System Status present */
	t_Bool mrva;
    /* MRVA function */
    t_Bool ramld;
    /* RAMLD function */
    t_Bool ramhd;
    /* RAMHD function */
    t_Bool msaw;
    /* MSAW function */
    t_Bool apw;
    /* APW function */
    t_Bool clam;
    /* CLAM function */
    t_Bool stca;
    /* STCA function */
    t_Bool apm;
    /* APM function */
    t_Bool rimca;
    /* RIMCA function */
    t_Bool acasra;
    /* ACASRA function */
    t_Bool ntca;
    /* NTCA function */
    t_Bool dg;
    /* DG function */
    t_Bool of;
    /* OF function */
    t_Bool ol;
    /* OL function */
    t_Bool aiw;
    /* AIW function */
    t_Bool paiw;
    /* pAIW function */
    t_Bool ocat;
    /* OCAT function */
    t_Bool sam;
    /* SAM function */
    t_Bool vcd;
    /* VCD function */
    t_Bool cham;
    /* CHAM function */
    t_Bool dsam;
    /* DSAM function */
    t_Bool dbpsm_arr;
    /* DBPSM_ARR function */
    t_Bool dbpsm_dep;
    /* DBPSM_DEP function */
    t_Bool dbpsm_tl;
    /* DBPSM_TL function */
    t_Bool vram_crm;
    /* VRAM_CRM function */
    t_Bool vram_vtm;
    /* VRAM_VTM function */
    t_Bool vram_vrm;
    /* VRAM_VRM function */
    t_Bool ham_ad;
    /* HAM_AD function */
    t_Bool ham_rd;
    /* HAM_RD function */
    t_Bool ham_vd;
    /* HAM_VD function */
    t_Bool hvi;
    /* HVI function */
    t_Bool ltw;
    /* LTW function */
    t_Bool vpm;
    /* VPM function */
} t_Safety_Net_Function_System_status;
typedef struct
{
    t_Bool tc_present;
    /* TO CONFLICT present */
    t_Bool tca_present;
    /* TO CLOSEST APPROACH present */
    t_Bool chs_present;
    /* Current horizontal separation present */
    t_Bool mhs_present;
    /* Estimated minimum horizontal separation present */
    t_Bool cvs_present;
    /* Current vertical separation present */
    t_Bool mvs_present;
    /* Estimated minimum vertical separation present */
	t_Real value_tc;
	/* TIME TO CONFLICT unit:second*/
	t_Real value_tca;
	/* TIME TO CLOSEST APPROACH unit:second*/
	t_Real value_chs;
	/* Current horizontal separation unit:meters*/
	t_Real value_mhs;
	/* Estimated minimum horizontal separation unit:meters */
	t_Ui16 value_cvs;
	/* Current vertical separation unit:meters*/
	t_Ui16 value_mvs;
	/* Estimated minimum vertical separation unit:meters*/
} t_Conflict_Timing_and_Separation;
typedef struct
{
    t_Bool an_present;
    /* Name of the area involved in a Safety Net alarm present */
    t_Bool can_present;
    /* Name of Crossing Area Involved in a RIMCA present */
    t_Bool rt1_present;
    /* Designator of Runway/Taxiway 1 Involved in a RIMCA present */
    t_Bool rt2_present;
    /* Designator of Runway/Taxiway 2 Involved in a RIMCA present */
    t_Bool sb_present;
    /* Designator of Stop-Bar Involved in a RIMCA present */
    t_Bool g_present;
    /* Gate Designator (in 7 characters) of the approaching aircraft in a RIMCA present */
	char value_an[8+1];
	/* Name of the area involved in a Safety Net alarm*/
	char value_can[7+1];
	/* Name of Crossing Area Involved in a RIMCA*/
	char value_rt1[7+1];
	/* Designator of Runway/Taxiway 1 Involved in a RIMCA*/
	char value_rt2[7+1];
	/* Designator of Runway/Taxiway 2 Involved in a RIMCA */
	char value_sb[7+1];
	/* Designator of Stop-Bar Involved in a RIMCA*/
	char value_g[7+1];
	/* Gate Designator (in 7 characters) of the approaching aircraft in a RIMCAt*/
} t_Area_Definition;
typedef struct
{
    t_Bool cn_present;
    /* Conflict Nature present */
    t_Bool cc_present;
    /* Conflict Classification present */
    t_Bool cp_present;
    /* Conflict Probability present */
    t_Bool cd_present;
    /* Conflict Duration present */
	t_Bool value_mas;
	/* Conflict location in military airspace */
	t_Bool value_cas;
	/* Conflict location in civil airspace */
	t_Bool value_fld;
	/* Fast lateral divergence */
	t_Bool value_fvd;
	/* Fast vertical divergence */
	t_Bool value_type;
	/* Type of separation infringement */
	t_Bool value_cross;
	/* Crossing test */
	t_Bool value_div;
	/* Divergence test */
	t_Bool value_rrc;
	/* Runway/Runway crossing in RIMCAS */
	t_Bool value_rtc;
	/* Runway/Taxiway Crossing in RIMCAS */
	t_Bool value_mrva;
	/* MRVA */
	t_Bool value_vram_crm;
	/* VRAM CRM */
	t_Bool value_vram_vrm;
	/* VRAM VRM */
	t_Bool value_vram_vtm;
	/* VRAM VTM */
	t_Bool value_ham_hd;
	/* HAM HD */
	t_Bool value_ham_rd;
	/* HAM RD */
	t_Bool value_ham_vd;
	/* HAM VD */
	t_Bool value_dbpsm_arr;
	/* DBPSM ARR */
	t_Bool value_dbpsm_dep;
	/* DBPSM DEP */
	t_Bool value_dbpsm_tl;
	/* DBPSM TL */
	t_Bool value_aiw;
	/* AIW */
	t_Byte table_id;
	/* Table Id */
	t_Byte conflict_properties;
	/* Conflict Properties */
	t_Bool cs;
	/* Conflict Severity */
	t_Real probability;
	/* Conflict probability ;unit:%*/
	t_Real duration;
	/* Conflict duration ; unit :second*/
} t_Conflict_Characteristics;
typedef struct
{
    t_Bool aid_present;
    /* Aircraft Identifier 1/2 present */
    t_Bool m3a_present;
    /* Mode 3/A Code Aircraft 1/2 present */
    t_Bool cpw_present;
    /* Predicted Conflict Position 1/2 (WGS84) present */
    t_Bool cpc_present;
    /* Predicted Conflict Position 1/2 (Cartesian Coordinates) present */
    t_Bool tta_present;
    /* Time to Threshold Aircraft 1/2 present */
    t_Bool dta_present;
    /* Distance to Threshold Aircraft 1/2 present */
    t_Bool aca_present;
    /* Aircraft Characteristics Aircraft 1/2 present */
    t_Bool msa_present;
    /* Mode S Identifier Aircraft 1/2 present */
    t_Bool fp_present;
    /* Flight Plan Number Aircraft 1/2 present */
    t_Bool cf_present;
    /* Cleared Flight Level Aircraft 1/2 present */
	char aircraftid[7+1];
	/* Aircraft Identifier (in 7 characters) of Aircraft 1/2 Involved in the Conflict */
	t_Ui16 m3ac;
	/* Mode-3/A reply in octal representation */
    t_Strk_WGS84_Position conflict_wgs84_position;
    /* Conflict WGS-84 position */
    t_Geometric_Altitude conflict_altitude;
    /* Conflict height (above WGS-84); metres */
	t_Point conflict_position;
	/* Predicted Conflict Position Aircraft 1/2 in Cartesian Coordinates; metres */
	t_Real tota;
	/* Time to Threshold Aircraft 1/2; second*/
	t_Real dota;
	/* Distance to Threshold Aircraft 1/2; metres*/
	t_Bool gat;
	/* General Air Traffic */
	t_Bool fr;
	/* Flight Rules */
	t_Bool rvsm;
	/* RVSM */
	t_Bool hpr;
	/* HPR */
	t_Byte cdm;
	/* CDM */
	t_Bool pri;
	/* PRI */
	t_Bool gv;
	/* GV */
	char aircraft_id[M_AIRCRAFT_IDENTIFICATION_LENGTH+1];
	/* Aircraft Identification downloaded from Aircraft 1/2 involved in the Conflict if equipped with a Mode-S transponder */
	t_Si32 fpnum;
	/* Number of the Flight Plan Correlated to Aircraft 1/2 Involved in the Conflict; Number from 0 to 99 999 999*/
	t_Real cflel;
	/* Cleared Flight Level Aircraft 1/2 ;unit:meters*/
} t_Aircraft_Identification_characteristics;
typedef struct
{
    t_Bool present;
	/* JHTrack Status present */
	t_Bool jhco;
    /* CO */
    t_Byte jhsp;
    /* S/P */
    t_Bool jhm;
    /* M */
    t_Bool jhd;
    /* D */
    t_Bool jhl;
    /* L */
    t_Bool jhh;
    /* H */
    t_Bool jharr;
    /* ARR */
    t_Bool jhdep;
    /* DEP */
    t_Bool jhc;
    /* C */
	t_Bool jhhh;
	/* H->HH */
	t_Bool jhr;
	/* R */
	t_Bool jhk;
	/* K */
	t_Bool jha;
	/* A */
	t_Bool jhb;
	/* B */
	t_Byte jhac;
	/* AC */
	t_Byte jhst;
	/* ST */
} t_JHTrack_Status;
typedef struct
{
    t_Bool present;
	/* Target Report desc present */
	t_Bool typ;
	/* Target Report Desc TYP */
	t_Bool sim;
	/* Target Report Desc SIM */
	t_Byte psr;
	/* Target Report Desc PRI/SSR */
	t_Bool spi;
	/* Target Report Desc SPI */
	t_Bool fip;
	/* Target Report Desc FIP */
	t_Byte emg;
	/* Target Report Desc EMG */
	t_Bool d;
	/* Target Report Desc D */
	t_Bool mi;
	/* Target Report Desc MI */
	t_Bool pl;
	/* Target Report Desc PL */
} t_Target_Report_desc;
typedef struct
{
    t_Bool present;
    /* True airspeed present */
    t_Tres range_exceeded;
    /* "Range exceeded" indication */
    t_Real value;
    /* True airspeed; metres/second */
} t_True_Airspeed;
typedef struct
{
    t_Bool present;
    /* Vehicle fleet identification present */
    int value;
    /* Vehicle fleet identification */
} t_Vehicle_Fleet_Identification;
typedef struct
{
    t_Bool present;
    /* Velocity accuracy present */
    t_Byte value;
    /* Velocity accuracy */
} t_Velocity_Accuracy;
typedef struct
{
    t_Ui16 count;
    /* Number of warning/error conditions */
    t_Byte list[M_MAX_NUMBER_OF_WEC];
    /* List of warning/error conditions */
    t_Bool present;
    /* List of warning/error conditions present */
} t_WEC_List;
typedef struct
{
    t_Bool present;
    /* WGS-84 altitude present */
    t_Real value;
    /* WGS-84 altitude; metres */
} t_WGS84_Altitude;
typedef struct
{
    t_Bool high_precision;
    /* High-precision position */
    t_Bool present;
    /* WGS-84 position present */
    t_Real value_lat;
    /* WGS-84 latitude; radians */
    t_Real value_lon;
    /* WGS-84 longitude; radians */
} t_WGS84_Position;
typedef struct
{
    t_Bool present;
    /* X pulse(s) present */
    t_Tres value_m2;
    /* X pulse from SSR mode 2 */
    t_Tres value_m3a;
    /* X pulse from SSR mode 3/A */
    t_Tres value_mc;
    /* X pulse from SSR mode C */
} t_X_Pulses;
typedef struct 
{
    t_ACAS_Resolution_Advisory_Report acas_resolution_advisory_report;
    /* ACAS resolution advisory report */
    t_Aircraft_Operational_Status aircraft_operational_status;
    /* Aircraft operational status */
    t_Air_Speed air_speed;
    /* Air speed */
    t_Altitude_Reporting_Capability altitude_reporting_capability;
    /* Altitude reporting capability */
    t_Byte asterix_category;
    /* ASTERIX category */
    t_Barometric_Vertical_Rate barometric_vertical_rate;
    /* Barometric vertical rate */
    t_BDS_Register bds_registers[M_MAX_BDS_REGISTERS];
    /* BDS registers */
    t_Tres compact_position_reporting;
    /* CPR validation */
    t_Confidence_Level confidence_level;
    /* Confidence level */
    t_Data_Format data_format;
    /* Data format (origin) */
    t_Data_Source_Identifier data_source_identifier;
    /* Data source identifier */
    t_Time_of_Day detection_time;
    /* Measured detection time */
    t_Detection_Type detection_type;
    /* Detection type */
    t_Tres differential_correction;
    /* Differential correction */
    t_Emitter_Category emitter_category;
    /* Emitter category */
    t_Figure_of_Merit figure_of_merit;
    /* Figure of merit (position accuracy indication) */
    t_Final_State_Selected_Altitude final_selected_altitude;
    /* Final state selected altitude */
    t_Frame_Date frame_date;
    /* Frame date */
    t_Frame_Time frame_time;
    /* Frame time */
    t_Geometric_Altitude geometric_altitude;
    /* Geometric height (above WGS-84); metres */
    t_Geometric_Vertical_Rate geometric_vertical_rate;
    /* Geometric vertical rate */
    t_Bool ground_bit_set;
    /* ADS-B target reported to be on ground */
    t_Ground_Vector ground_vector;
    /* Ground speed and heading */
    t_Bool has_been_listed;
    /* ADS-B report has been listed */
    t_Tres independent_position_check_failed;
    /* Independent position check failed */
    t_Intermediate_State_Selected_Altitude intermediate_selected_altitude;
    /* Intermediate state selected altitude */
    t_Byte line_number;
    /* Board/line number */
    t_Link_Technology link_technology;
    /* Link technology indicator */
    t_Tres list_lookup_check_failed;
    /* List lookup check failed */
    t_Tres local_decoding_position_jump;
    /* Local decoding position jump */
    t_Magnetic_Heading magnetic_heading;
    /* Magnetic heading */
    t_Message_Amplitude message_amplitude;
    /* Message amplitude */
    t_Met_Information met_information;
    /* MET information */
    t_Mode_Info mode_3a_info;
    /* SSR mode 3/A information */
    t_Mode_C_Height mode_c_height;
    /* SSR mode C height */
    t_MOPS_Version mops_version;
    /* MOPS version */
    t_Tres nogo_bit_status;
    /* NOGO bit status */
    t_Quality_Indicators quality_indicators;
    /* Quality indicators */
    t_Tres range_check;
    /* Range check passed, CPR validation pending */
    t_Tres range_check_failed;
    /* Range check failed */
    t_Roll_Angle roll_angle;
    /* Roll angle */
    t_Tres selected_altitude_available;
    /* Selected altitude available */
    t_Sensor_Number sensor_number;
    /* Sensor number */
    t_Service_Identification service_identification;
    /* Service identification */
    t_Service_Management service_management;
    /* Service management */
    t_Bool special_position_indication;
    /* Special Position Indication flag */
    t_Aircraft_Address target_address;
    /* Target address */
    t_Target_Address_Type target_address_type;
    /* Target address type */
    t_Aircraft_Identification target_identification;
    /* Target identification */
    t_Target_Status target_status;
    /* Target status */
    t_Time_of_Day time_of_receipt;
    /* Time of receipt */
    t_Time_of_Day time_of_report;
    /* Time of ASTERIX report transmission */
    t_Bool to_be_listed;
    /* ADS-B report to be listed */
    t_Time_of_Day toa_position;
    /* Time of applicability for position */
    t_Time_of_Day toa_velocity;
    /* Time of applicability for velocity */
    t_Time_of_Day tor_position;
    /* Time of message receipt for position */
    t_Time_of_Day tor_velocity;
    /* Time of message receipt for velocity */
    t_Track_Angle_Rate track_angle_rate;
    /* Track angle rate */
    t_Track_Number track_number;
    /* Track number */
    t_True_Airspeed true_airspeed;
    /* True airspeed */
    t_Velocity_Accuracy velocity_accuracy;
    /* Velocity accuracy indication */
    t_WGS84_Position wgs84_position;
    /* WGS-84 position */
} t_Adsb;
typedef struct 
{
    t_ACAS_Resolution_Advisory_Report acas_resolution_advisory_report;
    /* ACAS resolution advisory report */
    t_Aircraft_Identification aircraft_identification;
    /* Aircraft identification */
    t_Antenna_Number antenna_number;
    /* Antenna number */
    t_Assumed_Height assumed_height;
    /* Assumed height */
    t_Byte asterix_category;
    /* ASTERIX category */
    t_Azimuth_Difference azimuth_difference;
    /* Azimuth difference between PSR and SSR plot */
    t_BDS_Register bds_registers[M_MAX_BDS_REGISTERS];
    /* BDS registers */
    t_Doppler_Speed calculated_doppler_speed;
    /* Calculated Doppler speed */
    t_Tres civil_emergency;
    /* Civil emergency indication */
    t_Computed_Position computed_position;
    /* Computed (Cartesian) position */
    t_Data_Format data_format;
    /* Data format (origin) */
    t_Data_Source_Identifier data_source_identifier;
    /* Data source identifier */
    t_Partial_Time_of_Day detection_ptod;
    /* Measured detection time (as partial time of day) */
    t_Time_of_Day detection_time;
    /* Measured detection time */
    t_Detection_Type detection_type;
    /* Detection type */
    t_Real elevation;
    /* Target elevation (above radar horizon); radians */
    t_Bool elevation_defined;
    /* Target elevation defined */
    t_Tres emergency_1;
    /* Emergency indication (A7500) */
    t_Tres emergency_2;
    /* Emergency indication (A7600) */
    t_Tres emergency_3;
    /* Emergency indication (A7700) */
    t_Time_of_Day estimated_time;
    /* Estimated detection time */
    t_Bool excessive_dt_fd;
    /* Excessive difference of time between frame
   time and detection time */
    t_Bool excessive_dt_fe;
    /* Excessive difference of time between frame
   time and estimated time */
    t_Frame_Date frame_date;
    /* Frame date */
    t_Frame_Time frame_time;
    /* Frame time */
    t_Bool from_rdp_chain_1;
    /* From RDP chain 1 */
    t_Bool from_rdp_chain_2;
    /* From RDP chain 2 */
    t_Tres fs_airborne;
    /* SSR mode S flight status: aircraft airborne */
    t_Tres fs_alert;
    /* SSR mode S flight status: alert */
    t_Tres fs_on_ground;
    /* SSR mode S flight status: aircraft on ground */
    t_Tres fs_spi;
    /* SSR mode S flight status: SPI */
    t_Ground_Vector ground_vector;
    /* Ground speed and heading */
    t_Bool has_been_listed;
    /* Radar target report has been listed */
    t_Height_3D height_3d;
    /* 3D radar height */
    t_Byte line_number;
    /* Board/line number */
    t_Mapped_Position mapped_position;
    /* Mapped (stereographic) position */
    t_Measured_Azimuth measured_azm;
    /* Measured azimuth */
    t_Measured_Range measured_rng;
    /* Measured range */
    t_Metric_Height metric_height;
    /* Metric height */
    t_Tres military_emergency;
    /* Military emergency indication */
    t_Tres military_ident;
    /* Military ident indication */
    t_Mode_Info mode_1_info;
    /* SSR mode 1 information */
    t_Mode_Info mode_2_info;
    /* SSR mode 2 information */
    t_Mode_Info mode_3a_info;
    /* SSR mode 3/A information */
    t_Mode_4_Info mode_4_info;
    /* SSR mode 4 information */
    t_Mode_C_Code mode_c_code;
    /* SSR mode C code */
    t_Mode_C_Height mode_c_height;
    /* SSR mode C height */
    t_Mode_S_Flags mode_s_flags;
    /* SSR mode S flags */
    t_Plot_Qualification plot_qualification;
    /* Plot qualification */
    t_Measured_Amplitude psr_amplitude;
    /* Amplitude of PSR reply */
    t_Runlength psr_runlength;
    /* PSR plot runlength */
    t_Radial_Speed radial_speed;
    /* Measured radial Doppler speed */
    t_Range_Difference range_difference;
    /* Range difference between PSR and SSR plot */
    t_Raw_Doppler_Speed raw_doppler_speed;
    /* Raw Doppler speed */
    t_Received_Power received_power;
    /* Received power */
    t_Reported_Track_Quality reported_track_quality;
	t_Reported_Track_Quality48 reported_track_quality48;//modify by 20250804 add
    /* Reported (radar) track quality */
    t_Reported_Track_Status reported_track_status;
    /* Reported (radar) track status */
	t_Track_Status track_status;   //modify by 20250806 add
	/* track status */
    t_Selected_Altitude selected_altitude;
    /* Selected altitude */
    t_Sensor_Number sensor_number;
    /* Sensor number */
    t_Tres special_position_indication;
    /* Special Position Indication flag */
    t_Measured_Amplitude ssr_amplitude;
    /* Amplitude of SSR reply */
    t_Replies_Count ssr_replies;
    /* Number of SSR replies */
    t_Runlength ssr_runlength;
    /* SSR plot runlength */
    t_Aircraft_Address target_address;
    /* Target address */
    t_Time_Delay time_delay;
    /* Time delay, i. e., difference between receiving and
   detection time */
    t_Tres to_be_cancelled;
    /* Radar track to be cancelled */
    t_Bool to_be_listed;
    /* Radar target report to be listed */
    t_Track_Number track_number;
    /* Track number */
    t_WEC_List wec_list;
    /* List of warning/error conditions */
    t_X_Pulses x_pulses;
    /* X pulses */
} t_Rtgt;
typedef struct 
{
    t_Message_Type message_type;
    /* Message type */

    t_Data_Source_Identifier data_source_identifier;
    /* Data source identifier */

	t_Data_Source_Identifier SDPS_id;
	/* SDPS Data source identifier SAC/SIC */
	
    t_Partial_Time_of_Day detection_ptod;
    /* Measured detection time (as partial time of day) */

    t_Track_Number track_number;
    /* Track number */

    t_Track_Number_pair track_number_pair;
    /* Track number 2 */

	t_Alert_ident alert_id;
	/* Alert Identifier */

	t_Alert_Status alert_status;
	/* Alert Status */

	t_Safety_Net_Function_System_status safety_net_function_system_status;
	/* Safety Net Function & System Status */

	t_Conflict_Timing_and_Separation conflict_timing_and_separation;
	/* Information on Timing and Aircraft Separation */

	t_Longitudinal_Deviation longitudinal_deviation;
	/* Longitudinal Deviation unit:meters*/

	t_Transversal_Distance_dev transversal_distance_deviation;
	/* Transversal Distance Deviation unit:meters*/

	t_Vertical_Deviation vertical_deviation;
	/* Vertical Deviation unit:meters*/

	t_Area_Definition area_definition;
	/* Area Definition */

  	t_FDPS_Sector_Control_id fdps_sector_position;
	/* FDPS Sector Control Identification Centre/Position */
	
	t_Conflict_Characteristics conflict_characteristics;
	/* Description of the Conflict Properties */

	t_Aircraft_Identification_characteristics aircraft_ident_charact1;
	/* Identification & Characteristics of Aircraft 1 Involved in the Conflict */

	t_Aircraft_Identification_characteristics aircraft_ident_charact2;
	/* Identification & Characteristics of Aircraft 2 Involved in the Conflict */

	t_Target_Report_desc target_report_desc;
	/* Target Report Desc */	

    t_Strk_WGS84_Position calculated_wgs84_position;
    /* Calculated WGS-84 position */

    t_Strk_Mode_Info mode_2_info;
    /* SSR mode 2 information */

    t_Strk_Mode_Info mode_3a_info;
    /* SSR mode 3/A information */

	t_Mode_C_Height mode_c_height;
    /* SSR mode C height */

	t_Mode_C_Height plan_height;
    /* SSR mode Plan height */

	t_Mode_C_Height cleared_height;
    /* SSR mode Cleared height */

	t_Mode_C_Height measured_height;
    /* SSR mode Measured height */

	t_Mode_C_Height barometric_height;
    /* SSR mode Barometric height */

	t_Time_of_Day tod;
	/* time of day;unit:10ms */

	t_JHTrack_Status track_status;
	/* Track Status */

	t_Control_authority ctrl_auth;
	/* Control authority */	

	t_Arr_Airport arr_airport;
	/* Arr Airporty */	

	t_Wake_turbulence wake_tur;
	/* Wake turbulence */	

	t_Track_speed_heading track_spd_deg;
	/* Track speed and heading  */

	t_Track_quality track_quality;
	/* Track quality */	

	t_Callsign callsign;
	/* Call sign */	
} t_Safe_Net_msg;
typedef struct 
{
    t_Batch_Number batch_number;
    /* Batch number */
    t_Data_Source_Identifier data_source_identifier;
    /* Data source identifier */
    t_Frame_Date frame_date;
    /* Frame date */
    t_Frame_Time frame_time;
    /* Frame time */
    t_Message_Type message_type;
    /* Message type */
    t_SDPS_Configuration_and_Status sdps_configuration_and_status;
    /* SDPS configuration and status */
    t_Service_Identification service_identification;
    /* Service identification */
    t_Service_Status_Report service_status_report;
    /* Service status report */
    t_WGS84_Position srp_position;
    /* WGS-84 position of system reference point */
    t_Time_of_Day time_of_message;
    /* Time of message */
} t_Step;
typedef struct 
{
    t_Byte asterix_category;
    /* ASTERIX category */
    t_Bool calculated_cartesian_velocity_accuracy_present;
    /* Accuracy of calculated Cartesian track
   velocity present */
    t_Bool calculated_polar_velocity_accuracy_present;
    /* Accuracy of calculated polar track velocity
   present */
    t_Bool calculated_polar_velocity_present;
    /* Calculated polar track velocity present */
    t_Bool calculated_position_accuracy_present;
    /* Calculated position accuracy present */
    t_Bool calculated_rate_of_climb_descent_accuracy_present;
    /* Accuracy of calculated rate of climb/descent
   present */
    t_Bool calculated_rate_of_turn_accuracy_present;
    /* Accuracy of calculated rate of turn present */
    t_Bool calculated_rate_of_turn_present;
    /* Calculated rate of turn present */
    t_Bool calculated_track_altitude_accuracy_present;
    /* Calculated track altitude accuracy present */
    t_Bool calculated_track_flight_level_accuracy_present;
    /* Accuracy of calculated track flight level
   present */
    t_Bool callsign_present;
    /* Callsign present */
    t_Bool category_of_turbulence_present;
    /* Category of turbulence present */
    t_Bool cleared_flight_level_present;
    /* Cleared flight level present */
    t_Bool control_position_present;
    /* Control position present */
    t_Data_Format data_format;
    /* Data format (origin) */
    t_Bool departure_airport_present;
    /* Departure airport present */
    t_Bool destination_airport_present;
    /* Destination airport present */
    t_Bool flight_category_present;
    /* Flight category present */
    t_Bool fpps_sacsic_present;
    /* FPPS SAC/SIC present */
    t_Bool mode_4_info_present;
    /* SSR mode 4 information present */
    t_Bool mode_of_flight_probabilities_present;
    /* Calculated mode of flight probabilities present */
    t_Bool most_reliable_height_present;
    /* Most reliable height present */
    t_Bool pln_number_present;
    /* PLN number present */
    t_Bool plot_mode_3a_age_present;
    /* Plot age for SSR mode 3/A present */
    t_Bool plot_mode_c_age_present;
    /* Plot age for SSR mode C present */
    t_Bool position_uncertainty_present;
    /* Position uncertainty present */
    t_Bool track_mode_3a_age_present;
    /* Track age for SSR mode 3/A code present */
    t_Bool track_psr_age_present;
    /* Track age for PSR detection present */
    t_Bool track_ssr_age_present;
    /* Track age for SSR detection present */
    t_Bool track_numbering_indicator_present;
    /* Track numbering indicator present */
    t_Bool track_quality_present;
    /* Track quality present */
    t_Bool type_of_aircraft_present;
    /* Type of aircraft present */
    t_Bool type_of_message_present;
    /* Type of message present */
    t_Bool user_number_present;
    /* User number present */
	//modify by 20250807 add
    t_Bool xy_covariance_component_present;
    /* XY covariance component */
    t_Bool wgs84_track_position_accuracy_present;
    /* Estimated Accuracy Of Track Position (WGS-84) */

    t_ACAS_Resolution_Advisory_Report acas_resolution_advisory_report;
    /* ACAS resolution advisory report */
    t_Tres adsb_blunder_detected;
    /* ADS-B blunder detected */
    t_Aircraft_Address aircraft_address;
    /* Technical SSR mode S address */
    t_Aircraft_Identification aircraft_identification;
    /* Aircraft identification */
    t_Tres amalgamated_track;
    /* Amalgamated track */
    t_Tres assigned_code_conflict;
    /* Conflict in assigned SSR mode 3/A code */
    t_Tres background_service;
    /* Background (not complementary) service */
    t_Barometric_Vertical_Rate barometric_vertical_rate;
    /* Barometric vertical rate */
    t_Computed_Acceleration calculated_acceleration;
    /* Calculated Cartesian acceleration */
    t_Computed_Velocity calculated_cartesian_velocity;
    /* Calculated Cartesian velocity */
    t_Computed_Position calculated_position;
    /* Calculated Cartesian position */
    t_Strk_Vertical_Rate calculated_rate_of_climb_descent;
    /* Calculated rate of climb/descent */
	//modify by 20250807 add
	t_Real xy_covariance_component;
	/*(COV) XY Covariance Component in two’s complement form */
	
    t_Real calculated_rate_of_climb_descent_accuracy;
    /* Accuracy of calculated rate of climb/descent;
   feet/minute */
    t_Real calculated_rate_of_turn;
    /* Calculated rate of turn; degrees/second */
    t_Real calculated_rate_of_turn_accuracy;
    /* Accuracy of calculated rate of turn;
   degrees/second */
    t_Computed_Altitude calculated_track_altitude;
    /* Calculated track altitude */
    t_Real calculated_track_altitude_accuracy;
    /* Accuracy of calculated track altitude; meters */
    t_Flight_Level calculated_track_flight_level;
    /* Calculated track flight level */
    t_Si16 calculated_track_flight_level_accuracy;
    /* Accuracy of calculated track flight level;
   25 feet */
    t_Real calculated_track_heading;
    /* Calculated track heading; radians */
    t_Real calculated_track_heading_accuracy;
    /* Accuracy of calculated track heading;
   degrees */
    t_Real calculated_track_speed;
    /* Calculated track speed; metres/second */
    t_Real calculated_track_speed_accuracy;
    /* Accuracy of calculated track speed; knots */
    t_Strk_WGS84_Position calculated_wgs84_position;
    /* Calculated WGS-84 position */
    t_Real calculated_x_position_accuracy;
    /* Calculated x position accuracy; nautical miles */
    t_Real calculated_x_velocity_accuracy;
    /* Accuracy of calculated x velocity; knots */
    t_Real calculated_y_position_accuracy;
    /* Calculated y position accuracy; nautical miles */
    t_Real calculated_y_velocity_accuracy;
    /* Accuracy of calculated y velocity; knots */
	//modify by 20250807 add
	t_Real wgs84_track_position_lat_accuracy;
	/*latitude accuracy for WGS-84 */
	t_Real wgs84_track_position_lon_accuracy;
	/*Longitude accuracy for WGS-84 */
    t_Callsign callsign;
    /* Callsign */
    char category_of_turbulence;
    /* Category of turbulence */
    t_Si16 cleared_flight_level;
    /* Current cleared flight level; 25 feet */
    t_Tres coasted_track;
    /* Coasted track indication */
    t_Communications_Capability communications_capability;
    /* Communications capability of the transponder */
    t_Ui16 control_position;
    /* Current control position */
    t_Data_Ages data_ages;
    /* Data ages */
    char departure_airport[4 + 1];
    /* Departure airport */
    char destination_airport[4 + 1];
    /* Destination airport */
    t_Final_State_Selected_Altitude final_state_selected_altitude;
    /* Final state selected altitude */
    t_Byte flight_category;
    /* Flight category */
    t_Tres flight_plan_correlated;
    /* Flight plan correlated */
    t_Flight_Status flight_status;
    /* Flight status */
    t_Tres formation_flight;
    /* Formation flight indication */
    t_Ui16 fpps_sacsic;
    /* FPPS SAC/SIC */
    t_Frame_Date frame_date;
    /* Frame date */
    t_Frame_Time frame_time;
    /* Frame time */
    t_Bool from_reference_trajectory;
    /* From reference trajectory */
    t_Geometric_Altitude geometric_altitude;
    /* Geometric altitude */
    t_Geometric_Vertical_Rate geometric_vertical_rate;
    /* Geometric vertical rate */
    t_Tres ghost_track;
    /* System track marked as ghost */
    t_Ground_Vector ground_vector;
    /* Ground speed and heading */
    t_Bool has_been_listed;
    /* System track information has been listed */
    t_Indicated_Airspeed indicated_airspeed;
    /* Indicated airspeed */
    t_Data_Source_Identifier last_updating_sensor;
    /* Last updating sensor (SAC/SIC) */
    t_Byte line_number;
    /* Board/line number */
    t_Track_Number local_track_number;
    /* Local track number */
    t_Mach_Number mach_number;
    /* Air speed - Mach number */
    t_Magnetic_Heading magnetic_heading;
    /* Magnetic heading */
    t_Tres manoeuvring_track;
    /* System track marked as manoeuvring */
    t_Measured_Information measured_information;
    /* Measured information */
    t_Flight_Level measured_track_mode_c_height;
    /* Measured track mode C height */
    t_Tres military_emergency;
    /* Military emergency indication */
    t_Tres military_ident;
    /* Military identification */
    t_Bool miss_update;
    /* MISS (not PLOT) update */
    t_Strk_Mode_Info mode_1_info;
    /* SSR mode 1 information */
    t_Strk_Mode_Info mode_2_info;
    /* SSR mode 2 information */
    t_Strk_Mode_Info mode_3a_info;
    /* SSR mode 3/A information */
    t_Byte mode_4_info;
    /* SSR mode 4 information */
    t_Strk_Mode5_Data mode_5_data;
    /* SSR mode 5 data */
    t_Strk_Mode5_Info mode_5_info;
    /* SSR mode 5 information */
    t_Strk_Mode_of_Flight mode_of_flight;
    /* Calculated mode of flight */
    t_Mode_S_MB_Data mode_s_mb_data;
    /* SSR mode S MB data (BDS registers) */
    t_Byte mof_longitudinal_probability;
    /* Probability for this mode of flight */
    t_Byte mof_transversal_probability;
    /* Probability for this mode of flight */
    t_Byte mof_vertical_probability;
    /* Probability for this mode of flight */
    t_Byte most_reliable_height;
    /* Most reliable height */
    /*  0 ... barometric altitude,
    1 ... geometric altitude
*/
    t_Tres multi_sensor_track;
    /* Multi-sensor or mono-sensor track */
    t_Tres observed_by_ads;
    /* Observed by ADS */
    t_Tres observed_by_mds;
    /* Observed by SSR mode S */
    t_Tres observed_by_psr;
    /* Observed by PSR */
    t_Tres observed_by_ssr;
    /* Observed by SSR */
    t_Ui16 pln_number;
    /* PLN number */
    t_Real plot_mode_3a_age;
    /* Age of the last SSR mode 3/A used to update
   the track; seconds */
    t_Real plot_mode_c_age;
    /* Age of the last SSR mode C used to update
   the track; seconds */
    t_Byte position_uncertainty;
    /* Position uncertainty */
    t_Tres possible_split_pair;
    /* Possibly a component of a split track pair */
    t_Tres possible_split_parent;
    /* Parent of a possible split track */
    t_Tres possible_split_track;
    /* Possibly a split track */
    t_Strk_Selected_Altitude selected_altitude;
    /* Selected altitude */
    t_Sensor_Number sensor_number;
    /* Sensor number */
    t_Data_Source_Identifier server_sacsic;
    /* Server SAC/SIC */
    t_Service_Identification service_identification;
    /* Service identification */
    t_Tres simulated;
    /* Simulated or active system track flag */
    t_Tres slave_track_promotion;
    /* Slave track promotion */
    t_Tres special_position_indication;
    /* Special position indication */
    t_Tres special_used_code;
    /* Special used SSR mode 3/A code */
    int split_qualification_factor;
    /* Qualification factor for split pair */
    t_Strk_Target_Size target_size;
    /* Target size and orientation */
    t_Tres tentative_track;
    /* Tentative or confirmed track */
    t_Tres test_target;
    /* Test target track flag */
    t_Time_Delay time_delay;
    /* Time delay, i. e., difference between receiving and
   last update time */
    t_Time_of_Day time_of_last_update;
    /* Time of last update */
    t_Time_of_Day time_of_message;
    /* Time of message */
    t_Bool to_be_listed;
    /* System track information to be listed */
    t_Tres track_created;
    /* Track created */
    t_Real track_mode_3a_age;
    /* Age of last detection of SSR mode 3/A;
   seconds */
    t_Track_Number track_number;
    /* Track number */
    t_Byte track_numbering_indicator;
    /* Track numbering indicator */
    t_Byte track_position_coding_precision;
    /* Track position coding precision:
   0 ... 1/64 nmi
   1 ... 1/32 nmi
*/
    t_Real track_psr_age;
    /* Age of last primary plot or local track
   used to update the track; seconds */
    t_Byte track_quality;
    /* Track quality */
    t_Real track_ssr_age;
    /* Age of last secondary plot or local track
   used to update the track; seconds */
    t_Bool track_status_present;
    /* Track status present */
    t_Tres track_terminated;
    /* Track terminated */
    t_Tres track_with_aircraft_derived_data;
    /* Track updated with aircraft derived data */
    t_Tres transponder_delay_correction;
    /* Accurate estimation of transponder delay */
    t_True_Airspeed true_airspeed;
    /* True airspeed */
    char type_of_aircraft[4 + 1];
    /* Type of aircraft */
    t_Byte type_of_message;
    /* Type of message (family, nature) */
    t_Strk_Update_Ages update_ages;
    /* System track update ages */
    t_Ui16 user_number;
    /* User number */
    t_Vehicle_Fleet_Identification vehicle_fleet_identification;
    /* Vehicle fleet identification */

	//modify by 20250808 add for cat062/080 Structure of Fourth/Fifth Extent
	t_Byte surveillance_data_status;
	/* cat062/080 Surveillance Data Status*/
	t_Byte emergency_status_indication;
	/* cat062/080 Emergency Status Indication*/
	t_Byte potential_false_track_indication;
	/* cat062/080 Potential False Track Indication*/
	t_Byte track_created_updated_with_fpl_data;
	/* cat062/080 Track created / updated with FPL data*/
	t_Byte duplicate_mode_3a_code;
	/* cat062/080 Duplicate Mode 3/A Code*/
	t_Byte duplicate_flight_plan;
	/* cat062/080 Duplicate Flight Plan*/
	t_Byte duplicate_flight_plan_due_to_manual_correlation;
	/* cat062/080 Duplicate Flight Plan due to manual correlation*/
} t_Strk;
typedef struct 
{
    t_Byte asterix_category;
    /* ASTERIX category */
    t_Data_Format data_format;
    /* Data format */
    t_Frame_Date frame_date;
    /* Frame date */
    t_Frame_Time frame_time;
    /* Frame time */
    t_Byte line_number;
    /* Board/line number */
    t_Detection_Type detection_type;
    /* Detection type */
	t_Adsb_Plus_Data_Source_Identifier adsb_plus_data_source_id;
	/* ADS-B Plus DATA SOURCE */
	t_Adsb_Plus_Aircraft_Category adsb_plus_aircraft_cat;
	/* ADS-B Plus Aircraft Category */
	t_Time_of_Day time_of_day;
	/* time of day;unit:ms */
	t_Adsb_Plus_Daily_time_precision tod_pre;
	/* Daily time precision;unit:ms */
	t_Adsb_Plus_Target_report_descriptor target_report_desc;
	/* Target report descriptor */
	t_Aircraft_Address aircraft_address;
	/* Target address */
	t_Quality_Factor quality_factor;
	/* Quality factor */
	t_Speed_Precision spd_pre;
	/* Speed precision */
	t_Predefined_Trace pre_trace;
	/* Predefined Trace */
    t_Strk_WGS84_Position target_wgs84_position;
    /* Conflict WGS-84 position */
    t_WGS84_Altitude geometric_altitude;
    /* Geometric height (above WGS-84); metres */
    t_WGS84_Altitude barometric_altitude;
    /* Barometric height(WGS-84) :metres */
    t_Intermediate_State_Selected_Altitude intermediate_selected_altitude;
    /* Intermediate state selected altitude */
    t_Final_State_Selected_Altitude final_selected_altitude;
    /* Final state selected altitude */
    t_Air_Speed air_speed;
    /* Air speed */
    t_True_Airspeed true_airspeed;
    /* True airspeed */
    t_Magnetic_Heading magnetic_heading;
    /* Magnetic heading */
    t_Barometric_Vertical_Rate barometric_vertical_rate;
    /* Barometric vertical rate */
    t_Geometric_Vertical_Rate geometric_vertical_rate;
    /* Geometric vertical rate */
    t_Ground_Vector ground_vector;
    /* Ground speed and heading */
    t_Turning_Angle_Rate turning_angle_rate;
    /* Turning angle rate */	
	t_Callsign callsign;
	/* Call sign */	
    t_Adsb_Plus_Target_Status target_status;
    /* Target status */
    t_Link_Technology link_technology;
    /* Link technology indicator */
    t_Meteorological_Information meteor_info;
    /* Meteorological information */
    t_Roll_Angle roll_angle;
    /* Roll angle */
}t_Adsb_Plus;

/* ------- 解析缓冲区全局变量（定义在 pub.c，原 zcsddl globals） ------- */
extern t_Safe_Net_msg snmsg;   /* cat004 安全网报文缓冲 */
extern t_Adsb adsb;            /* ADS-B 报文缓冲 */
extern t_Adsb_Plus adsb_p;     /* ADS-B Plus 报文缓冲 */
extern t_Rtgt rtgt;            /* 雷达航迹缓冲 */
extern t_Strk strk;            /* Strk 目标报告缓冲 */
extern t_Step step;            /* 系统图景 step 缓冲 */
extern t_Byte service_identification;  /* 服务标识 */

#endif /* PUB_ADSB_TYPES_H */
