// -[DLWMkcpAckSegment putTimestamp:] @ 0x100451278
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpAckSegment putTimestamp:](DLWMkcpAckSegment *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19

  v3 = *(_QWORD *)&a3;
  if ( a3 - -[DLWMkcpAckSegment timestamp](self, "timestamp") <= 0x7FFFFFFE )
    -[DLWMkcpAckSegment setTimestamp:](self, "setTimestamp:", v3);
}
