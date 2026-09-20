// -[DLWSSHSession isFull] @ 0x1000e8d04 size=0x4c
bool __cdecl -[DLWSSHSession isFull](DLWSSHSession *self, SEL a2)
{
  unsigned __int64 v3; // x20

  v3 = -[DLWMuxSession reuseTimes](self, "reuseTimes");
  return v3 > -[DLWMuxSession maxReuseTimes](self, "maxReuseTimes") || -[DLWMuxSession total](self, "total") > 9;
}