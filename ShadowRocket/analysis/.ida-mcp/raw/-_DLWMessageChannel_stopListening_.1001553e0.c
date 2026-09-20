// -[DLWMessageChannel stopListening] @ 0x1001553e0
// attributes: thunk
void __cdecl -[DLWMessageChannel stopListening](DLWMessageChannel *self, SEL a2)
{
  -[DLWMessageChannel stopDarwinNotificationListening](self, "stopDarwinNotificationListening");
}
