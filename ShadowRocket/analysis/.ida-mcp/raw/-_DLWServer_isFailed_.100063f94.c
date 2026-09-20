// -[DLWServer isFailed] @ 0x100063f94
bool __cdecl -[DLWServer isFailed](DLWServer *self, SEL a2)
{
  return -[DLWServer ping](self, "ping") < 0 || -[DLWServer fails](self, "fails") > 0;
}
