// -[DLWLwipSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:] @ 0x100012c40
void __cdecl -[DLWLwipSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        DLWLwipSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  id v12; // x0
  void *v13; // x19
  NSObject *socketQueue; // x24
  _QWORD v15[5]; // [xsp+0h] [xbp-90h] BYREF
  id v16; // [xsp+28h] [xbp-68h]
  unsigned __int64 v17; // [xsp+30h] [xbp-60h]
  signed __int64 v18; // [xsp+38h] [xbp-58h]
  double v19; // [xsp+40h] [xbp-50h]
  unsigned __int64 v20; // [xsp+48h] [xbp-48h]

  v12 = objc_retain(a5);
  v13 = v12;
  if ( a3 )
  {
    socketQueue = (NSObject *)self->socketQueue;
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_100012D04;
    v15[3] = &unk_100718B50;
    v15[4] = self;
    v17 = a3;
    v18 = a7;
    v19 = a4;
    v16 = objc_retain(v12);
    v20 = a6;
    dispatch_async(socketQueue, v15);
    objc_release(v16);
  }
  objc_release(v13);
}
