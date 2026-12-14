#ifndef _SYSCTL_H
#define _SYSCTL_H

#include <stdint.h>


#define SYSCTL          (((volatile uint32_t *)0x400fe000))


enum {
  SYSCTL_RIS =            (0x050 >> 2),
#define   SYSCTL_RIS_MOSCPUPRIS   (1<<8)
  SYSCTL_MISC =           (0x058 >> 2),
#define   SYSCTL_MISC_MOSCPUMIS   (1<<8)
  SYSCTL_MOSCCTL =        (0x07C >> 2),
#define   SYSCTL_MOSCCTL_OSCRNG   (1<<4)
#define   SYSCTL_MOSCCTL_PWRDN    (1<<3)
#define   SYSCTL_MOSCCTL_NOXTAL   (1<<2)
#define   SYSCTL_MOSCCTL_MOSCIM   (1<<1)
#define   SYSCTL_MOSCCTL_CVAL     (1<<0)
  SYSCTL_RSCLKCFG =       (0x0B0 >> 2),
#define   SYSCTL_RSCLKCFG_MEMTIMU (1<<31)
#define   SYSCTL_RSCLKCFG_NEWFREQ (1<<30)
#define   SYSCTL_RSCLKCFG_USEPLL  (1<<28)
#define   SYSCTL_RSCLKCFG_PLLSRC_M     (0b1111 << 24)
#define   SYSCTL_RSCLKCFG_PLLSRC_MOSC  (3 << 24)
#define   SYSCTL_RSCLKCFG_OSCSRC_M     (0b1111 << 20)
#define   SYSCTL_RSCLKCFG_OSCSRC_MOSC  (3 << 20)
#define   SYSCTL_RSCLKCFG_OSYSDIV_M    (0x3ff << 10)
#define   SYSCTL_RSCLKCFG_PSYSDIV_M    (0x3ff << 0)
#define   SYSCTL_RSCLKCFG_PSYSDIV_3    3
   SYSCTL_MEMTIM0 =       (0x0C0 >> 2),
#define   SYSCTL_MEMTIM0_EBCHT_M   (0b1111 << 22)
#define   SYSCTL_MEMTIM0_EBCHT_3_5 (6 << 22)
#define   SYSCTL_MEMTIM0_EBCE      (1 <<21)
#define   SYSCTL_MEMTIM0_EWS_M     (0b1111 << 16)
#define   SYSCTL_MEMTIM0_EWS_6     (6 << 16)
#define   SYSCTL_MEMTIM0_FBCHT_M   (0b1111 << 6)
#define   SYSCTL_MEMTIM0_FBCHT_3_5 (6 << 6)
#define   SYSCTL_MEMTIM0_FBCE      (1 << 5)
#define   SYSCTL_MEMTIM0_FWS_M     (0b1111 << 0)
#define   SYSCTL_MEMTIM0_FWS_6     (6 << 0)
   SYSCTL_PLLFREQ0 =      (0x160 >> 2),
#define   SYSCTL_PLLFREQ0_PLLPWR   (1 << 23)
#define   SYSCTL_PLLFREQ0_MFRAC_M  (0x3ff << 10)
#define   SYSCTL_PLLFREQ0_MFRAC_S  10
#define   SYSCTL_PLLFREQ0_MINT_M   (0x3ff << 0)
#define   SYSCTL_PLLFREQ0_MINT_S   0
   SYSCTL_PLLFREQ1 =      (0x164 >> 2),
#define   SYSCTL_PLLFREQ1_Q_M      (0x1f << 8)
#define   SYSCTL_PLLFREQ1_Q_S      8
#define   SYSCTL_PLLFREQ1_N_M      (0x1f << 0)
#define   SYSCTL_PLLFREQ1_N_S      0
  SYSCTL_PLLSTAT =        (0x168 >> 2),
  SYSCTL_RCGCTIMER =       (0x604 >> 2),
#define SYSCTL_RCGCTIMER_TIMER3   (1 << 3)

  SYSCTL_RCGCGPIO =       (0x608 >> 2),
#define   SYSCTL_RCGCGPIO_PORTD   (1 << 3)
#define   SYSCTL_RCGCGPIO_PORTE   (1 << 4)
#define   SYSCTL_RCGCGPIO_PORTJ   (1 << 8)
#define   SYSCTL_RCGCGPIO_PORTL   (1 << 10)
#define   SYSCTL_RCGCGPIO_PORTN   (1 << 12)

  SYSCTL_PRTIMER =         (0xA04 >> 2),
  #define SYSCTL_PRTIMER_TIMER3     (1 << 3)
};

#endif
