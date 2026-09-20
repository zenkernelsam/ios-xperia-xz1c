// -[DLWLwipSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x100012aa8
void __cdecl -[DLWLwipSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        DLWLwipSocket *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  id v12; // x0
  NSObject *socketQueue; // x23
  id v14; // x19
  _QWORD v15[5]; // [xsp+0h] [xbp-90h] BYREF
  id v16; // [xsp+28h] [xbp-68h]
  unsigned __int64 v17; // [xsp+30h] [xbp-60h]
  signed __int64 v18; // [xsp+38h] [xbp-58h]
  double v19; // [xsp+40h] [xbp-50h]
  unsigned __int64 v20; // [xsp+48h] [xbp-48h]

  v12 = objc_retain(a4);
  socketQueue = (NSObject *)self->socketQueue;
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_100012B60;
  v15[3] = &unk_100718B50;
  v17 = a6;
  v18 = a7;
  v19 = a3;
  v15[4] = self;
  v16 = v12;
  v20 = a5;
  v14 = objc_retain(v12);
  dispatch_async(socketQueue, v15);
  objc_release(v16);
  objc_release(v14);
}
