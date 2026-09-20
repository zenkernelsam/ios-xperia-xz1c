// -[DLWMessageChannel startDarwinNotificationListening] @ 0x1001557e0
void __cdecl -[DLWMessageChannel startDarwinNotificationListening](DLWMessageChannel *self, SEL a2)
{
  __CFNotificationCenter *DarwinNotifyCenter; // x20

  if ( !-[DLWMessageChannel darwinNotificationListening](self, "darwinNotificationListening") )
  {
    -[DLWMessageChannel setDarwinNotificationListening:](self, "setDarwinNotificationListening:", 1);
    DarwinNotifyCenter = CFNotificationCenterGetDarwinNotifyCenter();
    CFNotificationCenterAddObserver(
      DarwinNotifyCenter,
      self,
      (CFNotificationCallback)sub_100155848,
      (CFStringRef)-[DLWMessageChannel darwinNotificationName](self, "darwinNotificationName"),
      0,
      CFNotificationSuspensionBehaviorDeliverImmediately);
  }
}
