// -[DLWMkcpReceivingWorker processSegment:] @ 0x100450370
void __cdecl -[DLWMkcpReceivingWorker processSegment:](DLWMkcpReceivingWorker *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  unsigned int v6; // w22
  DLWMkcpAckList *v7; // x22
  DLWMkcpAckList *v8; // x22
  DLWMkcpReceivingWindow *v9; // x20

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "number");
  v6 = (_DWORD)v5 - -[DLWMkcpReceivingWorker nextNumber](self, "nextNumber");
  if ( v6 < -[DLWMkcpReceivingWorker windowSize](self, "windowSize") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker ackList](self, "ackList"));
    -[DLWMkcpAckList clear:](v7, "clear:", objc_msgSend(v4, "sendingNext"));
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker ackList](self, "ackList"));
    -[DLWMkcpAckList addNumber:timestamp:](v8, "addNumber:timestamp:", v5, objc_msgSend(v4, "timestamp"));
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker window](self, "window"));
    -[DLWMkcpReceivingWindow setDataSegment:forUid:](v9, "setDataSegment:forUid:", v4, objc_msgSend(v4, "number"));
    objc_release(v9);
  }
  objc_release(v4);
}
