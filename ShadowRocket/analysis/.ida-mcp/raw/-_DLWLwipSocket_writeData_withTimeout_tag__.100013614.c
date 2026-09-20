// -[DLWLwipSocket writeData:withTimeout:tag:] @ 0x100013614
void __cdecl -[DLWLwipSocket writeData:withTimeout:tag:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        double a4,
        signed __int64 a5)
{
  id v8; // x19
  NSObject *socketQueue; // x22
  _QWORD v10[5]; // [xsp+0h] [xbp-70h] BYREF
  id v11; // [xsp+28h] [xbp-48h]
  signed __int64 v12; // [xsp+30h] [xbp-40h]
  double v13; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a3);
  if ( objc_msgSend(v8, "length") )
  {
    socketQueue = (NSObject *)self->socketQueue;
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_1000136C4;
    v10[3] = &unk_100718B80;
    v10[4] = self;
    v11 = objc_retain(v8);
    v12 = a5;
    v13 = a4;
    dispatch_async(socketQueue, v10);
    objc_release(v11);
  }
  objc_release(v8);
}
