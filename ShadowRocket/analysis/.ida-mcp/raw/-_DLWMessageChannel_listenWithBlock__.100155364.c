// -[DLWMessageChannel listenWithBlock:] @ 0x100155364
void __cdecl -[DLWMessageChannel listenWithBlock:](DLWMessageChannel *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x20
  void *v6; // x21

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    v6 = objc_msgSend(v4, "copy");
    -[DLWMessageChannel setListenerBlock:](self, "setListenerBlock:", v6);
    objc_release(v6);
    -[DLWMessageChannel stopListening](self, "stopListening");
    if ( -[DLWMessageChannel shouldUseQueuedNotificationsForListening](self, "shouldUseQueuedNotificationsForListening") )
    {
      -[DLWMessageChannel startDarwinNotificationListening](self, "startDarwinNotificationListening");
      -[DLWMessageChannel drainQueuedMessages](self, "drainQueuedMessages");
    }
  }
  objc_release(v5);
}
