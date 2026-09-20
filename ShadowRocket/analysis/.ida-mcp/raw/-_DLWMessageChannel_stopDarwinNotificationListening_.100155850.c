// -[DLWMessageChannel stopDarwinNotificationListening] @ 0x100155850
void __cdecl -[DLWMessageChannel stopDarwinNotificationListening](DLWMessageChannel *self, SEL a2)
{
  __CFNotificationCenter *DarwinNotifyCenter; // x20

  if ( -[DLWMessageChannel darwinNotificationListening](self, "darwinNotificationListening") )
  {
    DarwinNotifyCenter = CFNotificationCenterGetDarwinNotifyCenter();
    CFNotificationCenterRemoveObserver(
      DarwinNotifyCenter,
      self,
      (CFNotificationName)-[DLWMessageChannel darwinNotificationName](self, "darwinNotificationName"),
      0);
    -[DLWMessageChannel setDarwinNotificationListening:](self, "setDarwinNotificationListening:", 0);
  }
}
