// -[DLWMkcpReceivingWorker write:] @ 0x100450648
void __cdecl -[DLWMkcpReceivingWorker write:](DLWMkcpReceivingWorker *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpConnection *v5; // x21
  DLWMkcpConnection *v6; // x21
  unsigned int v7; // w22
  DLWMkcpConnection *v8; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](self, "conn"));
  objc_msgSend(v4, "setConv:", -[DLWMkcpConnection conversation](v5, "conversation"));
  objc_release(v5);
  objc_msgSend(v4, "setReceivingNext:", -[DLWMkcpReceivingWorker nextNumber](self, "nextNumber"));
  objc_msgSend(
    v4,
    "setReceivingWindow:",
    -[DLWMkcpReceivingWorker windowSize](self, "windowSize") + -[DLWMkcpReceivingWorker nextNumber](self, "nextNumber"));
  objc_msgSend(v4, "setOption:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](self, "conn"));
  v7 = -[DLWMkcpConnection state](v6, "state");
  objc_release(v6);
  if ( v7 == 1 )
    objc_msgSend(v4, "setOption:", 1);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](self, "conn"));
  -[DLWMkcpConnection writeSegment:](v8, "writeSegment:", v4);
  objc_release(v8);
  objc_release(v4);
}
