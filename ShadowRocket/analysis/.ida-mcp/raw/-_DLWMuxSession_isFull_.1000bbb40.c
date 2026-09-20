// -[DLWMuxSession isFull] @ 0x1000bbb40 size=0x4c
bool __cdecl -[DLWMuxSession isFull](DLWMuxSession *self, SEL a2)
{
  unsigned __int64 v3; // x20

  v3 = -[DLWMuxSession reuseTimes](self, "reuseTimes");
  return v3 > -[DLWMuxSession maxReuseTimes](self, "maxReuseTimes") || -[DLWMuxSession total](self, "total") > 7;
}