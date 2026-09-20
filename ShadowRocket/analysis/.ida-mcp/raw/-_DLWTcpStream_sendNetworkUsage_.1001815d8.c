// -[DLWTcpStream sendNetworkUsage] @ 0x1001815d8
void __cdecl -[DLWTcpStream sendNetworkUsage](DLWTcpStream *self, SEL a2)
{
  DLWTcpStream *v3; // x19
  DLWNetworkUsage *v4; // x20
  DLWTcpStream *v5; // x19
  OS_dispatch_queue *v6; // x21
  _QWORD v7[4]; // [xsp+8h] [xbp-48h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  if ( -[DLWTcpStream pcb](self, "pcb") )
  {
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
    v3 = objc_retain(self);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_1001816B8;
    v7[3] = &unk_1007191B0;
    v8 = v3;
    v5 = objc_retain(v3);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v5, "queue"));
    -[DLWNetworkUsage readJSONWithBlock:queue:](v4, "readJSONWithBlock:queue:", v7, v6);
    objc_release(v6);
    objc_release(v4);
    objc_release(v8);
    objc_release(v5);
  }
}
