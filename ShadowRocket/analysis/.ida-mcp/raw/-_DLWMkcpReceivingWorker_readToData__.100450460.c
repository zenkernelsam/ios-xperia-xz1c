// -[DLWMkcpReceivingWorker readToData:] @ 0x100450460
unsigned __int64 __cdecl -[DLWMkcpReceivingWorker readToData:](DLWMkcpReceivingWorker *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  DLWMkcpReceivingWindow *v6; // x23
  id v7; // x22
  void *v8; // x23
  void *v9; // x23
  void *v10; // x20

  v4 = objc_retain(a3);
  while ( 1 )
  {
    v5 = objc_autoreleasePoolPush();
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker window](self, "window"));
    v7 = objc_retainAutoreleasedReturnValue(
           -[DLWMkcpReceivingWindow popSegmentForUid:](
             v6,
             "popSegmentForUid:",
             -[DLWMkcpReceivingWorker nextNumber](self, "nextNumber")));
    objc_release(v6);
    if ( !v7 )
      break;
    -[DLWMkcpReceivingWorker setNextNumber:](
      self,
      "setNextNumber:",
      -[DLWMkcpReceivingWorker nextNumber](self, "nextNumber") + 1);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "payload"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "payload"));
      objc_msgSend(v4, "appendData:", v9);
      objc_release(v9);
    }
    objc_release(v7);
    objc_autoreleasePoolPop(v5);
  }
  objc_autoreleasePoolPop(v5);
  v10 = objc_msgSend(v4, "length");
  objc_release(v4);
  return (unsigned __int64)v10;
}
