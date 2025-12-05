#include "tty.h"
#include "global.h"

pthread_mutex_t mutex;

volatile int STOP=FALSE;

int bt_fd;

#define BT_BAUDRATE B9600
struct sigaction sa;
pthread_t th_kb, bt_rev;
void * retval;


unsigned int gBTStatusFlag;
unsigned long int gBTDatas;

unsigned char Data_CalcFCS( unsigned char  *msg_ptr, unsigned char  len )
{
      unsigned char  x;
      unsigned char  xorResult;
 
      xorResult = 0;
 
      for ( x = 0; x < len; x++, msg_ptr++ )
        xorResult = xorResult ^ *msg_ptr;
 
      return ( xorResult );
}

void SigChild_Handler(int s)
{
        printf("stop!!!\n");
        STOP=TRUE;
}

unsigned long int GetBlueToothData(void)
{
	return gBTDatas;
}

unsigned int GetBlueToothStatus(void)
{
	return gBTStatusFlag;
}

void HandleBlueToothData(unsigned char  *_pData , unsigned char _len)
{
	//printf("handle bluetooth data\n");
	int i;
	char *pTemp;
	char *pHumi;

	pthread_mutex_lock(&mutex);
	
	pTemp = (char*)malloc(16);
	pHumi = (char*)malloc(16);	
	//gBTDatas = BUILD_UINT32(_pData[3], _pData[2], _pData[1], _pData[0]);	
	//printf("gBTDatas=%lu\n",gBTDatas);
	getsht11(_pData,pTemp,pHumi);
	free(pTemp);
	free(pHumi);	
	pthread_mutex_unlock(&mutex);	
}



//----------------------------------------------------------------------------------------
// calculates temperature [.C] and humidity [%RH] 
// input : humi [Ticks] (12 bit) 
// temp [Ticks] (14 bit) 
// output: humi [%RH] 
// temp [.C] 
//----------------------------------------------------------------------------------------
int calc_sth11(float *p_humidity ,float *p_temperature) 
{  
	int ret= 0;

	const float C1=-4.0; // for 12 Bit
	const float C2= 0.0405; // for 12 Bit
	const float C3=-0.0000028; // for 12 Bit
	const float T1=0.01; // for 14 Bit @ 5V
	const float T2=0.00008; // for 14 Bit @ 5V

	float rh=*p_humidity; // rh: Humidity [Ticks] 12 Bit
	float t=*p_temperature; // t: Temperature [Ticks] 14 Bit
	float rh_lin; // rh_lin: Humidity linear
	float rh_true; // rh_true: Temperature compensated humidity
	float t_C; // t_C : Temperature [C]
	t_C=t*0.01 - 42; //calc. Temperature from ticks to [C]
	rh_lin=C3*rh*rh + C2*rh + C1; //calc. Humidity from ticks to [%RH]
	rh_true=(t_C-25)*(T1+T2*rh)+rh_lin; //calc. Temperature compensated humidity [%RH]
	if(rh_true>100)rh_true=100; //cut if the value is outside of
	if(rh_true<0.1)rh_true=0.1; //the physical possible range
	*p_temperature=t_C; //return temperature [C]
	*p_humidity=rh_true; //return humidity[%RH]
	if (t_C>0)return ret = 1;
	return ret;	
} 

void getsht11(char *rData, char *pTemp, char *pHumi)
{
		int i=0,j=0;
		float temp,humi;
		uint8 tlen,hlen;
		int calcret=0;
		//char pTemp[4],pHumi[4];
		//char *pTemp;
		//char *pHumi;
		//pTemp = (char*)malloc(16);
		//pHumi = (char*)malloc(16);

		i = rData[1] * 256 + rData[0];
    j = rData[3] * 256 + rData[2];

		temp = (float)j;
		humi = (float)i;
		calcret = calc_sth11(&humi,&temp);
		if( ((int)temp) > 0  && 0 <= humi <= 100 && calcret) {
			tlen = sprintf(pTemp, "%d.%d",(int)temp,(int)((temp-(int)temp)*10));
			hlen = sprintf(pHumi, "%d.%d",(int)humi,(int)((humi-(int)humi)*10));
			printf("temp=%s\thumi=%s\n",pTemp,pHumi);
		}

		//free(pTemp);
		//free(pHumi);
}		
/*--------------------------------------------------------*/
void* KeyBoardPthread(void * data)
{
        int c;
	 int i,j,len;

	//pthread_detach(pthread_self());
	 
        for (;;){		 	
                c=getchar();
          	 //printf("getchar is :%d\n",c);
                if( (c== ENDMINITERM1) | (c==ENDMINITERM2)){
                        STOP=TRUE;
                        break ;
                }
		 
        }

        return NULL;
}
/*--------------------------------------------------------*/
/* modem input handler */
void* BlueToothRevPthread(void * data)
{
    printf("bluetooth rev pthread.\n");

    struct timeval tv;
    fd_set rfds;

    tv.tv_sec=15;
    tv.tv_usec=0;

    int nread;
    int i,j,ret,datalen;

    unsigned char buff[BUFSIZE]={0,};
    unsigned char databuf[BUFSIZE]={0,};
    ret = 0;
		
	//pthread_detach(pthread_self());
        while (STOP==FALSE)
        {
        	//printf("bt phread wait...\n");
		
	        tv.tv_sec=10;
	        tv.tv_usec=0;
			
	        FD_ZERO(&rfds);
	        FD_SET(bt_fd, &rfds);
		ret = select(1+bt_fd, &rfds, NULL, NULL, &tv);

	        if(ret >0)
	        {
	            //printf("bt select wait...\n");
	            if (FD_ISSET(bt_fd, &rfds))
	            {
	                gBTStatusFlag = 0x01;// any data of uart can flag it's status.
	                nread=tty_read(bt_fd,buff, 1);
	                //printf("readlen=%d\n", nread);
	                buff[nread]='\0';
	                //printf("0x%x\n",buff[0]);

	                    if(buff[0]==0xBB){
		                nread=tty_read(bt_fd,buff, 1);
		                //printf("readlen=%d\n", nread);
		                buff[nread]='\0';
		                //printf("0x%x\n",buff[0]);
	   	                if(buff[0]==0xFF){
	   		                nread=tty_read(bt_fd,buff, 1);
	   		                //printf("readlen=%d\n", nread);
	   		                buff[nread]='\0';
	   		                //printf("0x%x\n",buff[0]);
	   	                	 if(buff[0]==0x06){
		   		                nread=tty_read(bt_fd,buff, 1);
		   		                //printf("readlen=%d\n", nread);
		   		                buff[nread]='\0';
		   		                //printf("0x%x\n",buff[0]);
	   	                	 	 if(buff[0]==0x00){
			   		                nread=tty_read(bt_fd,buff, 1);
			   		                //printf("readlen=%d\n", nread);
			   		                buff[nread]='\0';
			   		                //printf("0x%x\n",buff[0]);
	   	                	 	 	 if(buff[0]==0x03){
				   		                nread=tty_read(bt_fd,databuf, 4);
				   		                //printf("read bt datalen=%d\n", nread);
				   		                buff[nread]='\0';
							         //printf("\n---BLUETH DATA:");			
				   		                //printf("0x%x",databuf[0]);
				   		                //printf("\t0x%x",databuf[1]);
				   		                //printf("\t0x%x",databuf[2]);
				   		                //printf("\t0x%x",databuf[3]);
								 //printf("\n");	
								 HandleBlueToothData(databuf, 4);
										
	   	                	 	 	}
									
	   	                	 	}
								
	   	                	 }

							
	   	                 }						
	
	                    }

	            }
		     else{
			 	//printf("not tty bt_fd.\n");
		     }		
	        }
		else if(ret == 0){
			printf("bt read wait timeout!!!\n");
			gBTStatusFlag = 0x00;
		}
		else{// ret <0
			printf("bt select error.\n");
			//perror(ret);
		}
		
	
        }
		
    	printf("exit from reading bt com\n");
        return NULL; /* wait for child to die or it will become a zombie */
}

int ComPthreadMonitorStart(void)
{
	gBTStatusFlag =0x0;
	gBTDatas = 0x0;

        tty_init(&bt_fd, "/dev/ttySAC2",BT_BAUDRATE);
		
        sa.sa_handler = SigChild_Handler;
        sa.sa_flags = 0;
        sigaction(SIGCHLD,&sa,NULL); /* handle dying child */
		
	pthread_mutex_init(&mutex, NULL);
	 
        pthread_create(&th_kb, NULL, KeyBoardPthread, 0);
		
	pthread_create(&bt_rev, NULL, BlueToothRevPthread, 0);	
		
	return 0;
}

int ComPthreadMonitorExit(void)
{

        pthread_join(th_kb, &retval);

        pthread_join(bt_rev, &retval);		
		
	pthread_mutex_destroy(&mutex);

        tty_end(bt_fd);

	return 0;
}
