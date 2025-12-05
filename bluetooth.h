#ifndef TTY_CTRL_H
#define TTY_CTRL_H


extern pthread_mutex_t mutex;

extern struct sigaction sa;
extern pthread_t th_kb, th_rev, th_send,bt_rev,rf_rev;
extern void * retval;

extern unsigned char gIntLock;

extern unsigned int gBTStatusFlag;
extern unsigned long int gBTDatas;
extern unsigned long int gRFDatas;

extern unsigned char Data_CalcFCS( unsigned char  *msg_ptr, unsigned char  len );
//extern int CMD_CalcFCS( unsigned char  *msg_ptr, unsigned char  len );
//extern int Data_PackageParser( unsigned char  *msg_ptr, unsigned char  len );

extern void HandleBlueToothData(unsigned char  *_pData , unsigned char _len);
extern unsigned int GetBlueToothStatus(void);
extern unsigned long int GetBlueToothData(void);

extern void HandleRFIDData(unsigned char  *_pData , unsigned char _len);
extern unsigned long int GetRFIDData(void);

extern int ComPthreadMonitorStart(void);
extern int ComPthreadMonitorExit(void);

#endif // TTY_CTRL_H
