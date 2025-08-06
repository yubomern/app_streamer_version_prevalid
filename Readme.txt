application principale : app_rtsp_108_v_final_stream.c

excutable :
./app_rtsp_108_v_final_stream stream8553.txt text8556.txt 1


verion prod : app_rtsp_server_prod_v1.c

excutable prod : app_rtsp_server_prod_v1 <stream>.txt  <text>  (1 | 0 ) 
example avec authentiifcation 
./app_rtsp_server_prod_v1 stream8553.txt text8556.txt 1
sans  authentiifcation 
./app_rtsp_server_prod_v1 stream8553.txt text8556.txt 0


killprocess 
stream_config.txt
port utilise pour ./killprocess <port>



sql  : 

"voip.alip.be"
"u_flux_RSTP"
"#flux_RSTP#!!"
"EAGLE_local"

table de base  : audit_log

ip : bannedip.txt   les liste de ips  ban 
si ip connect trouve liste ip   alors unauthorized  ip  ban.txt  logger  



auth par default
admin
power


login 

/sc.sh stream8555.txt stream_config.txt



admin

power1234



Makefile


clean :
make  clean 

clean all .o .db .log 


build :
make 



stream_config.txt

port   =  le meme pour ficheir configuartion 

./killproces  port 





