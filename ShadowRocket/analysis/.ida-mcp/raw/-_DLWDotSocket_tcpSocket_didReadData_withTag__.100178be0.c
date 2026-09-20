// -[DLWDotSocket tcpSocket:didReadData:withTag:] @ 0x100178be0 size=0x138
void __cdecl -[DLWDotSocket tcpSocket:didReadData:withTag:](
        DLWDotSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x0
  void *v10; // x20
  int v11; // w8
  double v12; // d0
  void *v13; // x0
  id v14; // x22
  unsigned __int16 v15; // [xsp+Eh] [xbp-22h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = v9;
  if ( a5 != 3 )
  {
    if ( a5 == 2 )
    {
      -[DLWDotSocket notifyDidReceiveData:](self, "notifyDidReceiveData:", v9);
    }
    else
    {
      if ( a5 != 1 )
      {
LABEL_9:
        v14 = v10;
        goto LABEL_13;
      }
      v15 = 0;
      objc_msgSend(v9, "getBytes:length:", &v15, 2);
      v11 = v15;
      v15 = __rev16(v15);
      if ( v11 )
      {
        v12 = -1.0;
        v13 = v8;
LABEL_8:
        objc_msgSend(v13, "readDataToLength:withTimeout:tag:", v12);
        goto LABEL_9;
      }
    }
    v12 = -1.0;
    v13 = v8;
    goto LABEL_8;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backendReadData:socket:](self, "backendReadData:socket:", v9, v8));
  objc_release(v10);
  if ( objc_msgSend(v14, "length") )
    -[DLWDotSocket parseDotBuffer:length:](
      self,
      "parseDotBuffer:length:",
      objc_msgSend(objc_retainAutorelease(v14), "bytes"),
      objc_msgSend(v14, "length"));
  objc_msgSend(v8, "readDataWithTimeout:tag:", 3, -1.0);
LABEL_13:
  objc_release(v14);
  objc_release(v8);
}