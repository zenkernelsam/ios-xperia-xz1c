// -[DLWMkcpReceivingWorker isDataAvailable] @ 0x10045056c
bool __cdecl -[DLWMkcpReceivingWorker isDataAvailable](DLWMkcpReceivingWorker *self, SEL a2)
{
  DLWMkcpReceivingWorker *v2; // x19
  DLWMkcpReceivingWindow *v3; // x20

  v2 = self;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker window](self, "window"));
  LOBYTE(v2) = -[DLWMkcpReceivingWindow hasSegmentForUid:](
                 v3,
                 "hasSegmentForUid:",
                 -[DLWMkcpReceivingWorker nextNumber](v2, "nextNumber"));
  objc_release(v3);
  return (char)v2;
}
