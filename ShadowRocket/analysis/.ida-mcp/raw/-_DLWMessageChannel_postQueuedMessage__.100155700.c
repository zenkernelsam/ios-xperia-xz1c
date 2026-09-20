// -[DLWMessageChannel postQueuedMessage:] @ 0x100155700
void __cdecl -[DLWMessageChannel postQueuedMessage:](DLWMessageChannel *self, SEL a2, id a3)
{
  id v4; // x21
  NSString *v5; // x22
  id v6; // x19
  id v7; // x21
  __CFNotificationCenter *DarwinNotifyCenter; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel listenerIdentifier](self, "listenerIdentifier"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[DLWMessageChannel dataWithMessage:channel:](
           &OBJC_CLASS___DLWMessageChannel,
           "dataWithMessage:channel:",
           v4,
           v5));
  objc_release(v4);
  objc_release(v5);
  if ( v6 )
  {
    -[DLWMessageChannel ensureQueuedMessagesDirectory](self, "ensureQueuedMessagesDirectory");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMessageChannel queuedMessagePath](self, "queuedMessagePath"));
    if ( (unsigned int)objc_msgSend(v6, "writeToFile:atomically:", v7, 1) )
    {
      DarwinNotifyCenter = CFNotificationCenterGetDarwinNotifyCenter();
      CFNotificationCenterPostNotification(
        DarwinNotifyCenter,
        (CFNotificationName)-[DLWMessageChannel darwinNotificationName](self, "darwinNotificationName"),
        0,
        0,
        1u);
    }
    objc_release(v7);
  }
  objc_release(v6);
}
