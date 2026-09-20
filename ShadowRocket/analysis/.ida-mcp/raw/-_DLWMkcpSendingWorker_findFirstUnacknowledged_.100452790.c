// -[DLWMkcpSendingWorker findFirstUnacknowledged] @ 0x100452790
void __cdecl -[DLWMkcpSendingWorker findFirstUnacknowledged](DLWMkcpSendingWorker *self, SEL a2)
{
  unsigned int v3; // w20
  DLWMkcpSendingWindow *v4; // x21
  unsigned __int8 v5; // w22
  DLWMkcpSendingWindow *v6; // x21

  v3 = -[DLWMkcpSendingWorker firstUnacknowledged](self, "firstUnacknowledged");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
  v5 = -[DLWMkcpSendingWindow isEmpty](v4, "isEmpty");
  objc_release(v4);
  if ( (v5 & 1) != 0 )
  {
    -[DLWMkcpSendingWorker setFirstUnacknowledged:](
      self,
      "setFirstUnacknowledged:",
      -[DLWMkcpSendingWorker nextNumber](self, "nextNumber"));
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
    -[DLWMkcpSendingWorker setFirstUnacknowledged:](
      self,
      "setFirstUnacknowledged:",
      -[DLWMkcpSendingWindow firstNumber](v6, "firstNumber"));
    objc_release(v6);
  }
  if ( -[DLWMkcpSendingWorker firstUnacknowledged](self, "firstUnacknowledged") != (v3 != 0) )
    -[DLWMkcpSendingWorker setFirstUnacknowledgedUpdated:](self, "setFirstUnacknowledgedUpdated:", 1);
}
