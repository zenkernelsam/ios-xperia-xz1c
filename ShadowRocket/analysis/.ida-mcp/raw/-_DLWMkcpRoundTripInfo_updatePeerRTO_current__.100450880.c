// -[DLWMkcpRoundTripInfo updatePeerRTO:current:] @ 0x100450880
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpRoundTripInfo updatePeerRTO:current:](
        DLWMkcpRoundTripInfo *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4)
{
  __int64 v4; // x21
  __int64 v5; // x19

  v4 = *(_QWORD *)&a4;
  v5 = *(_QWORD *)&a3;
  if ( a4 - -[DLWMkcpRoundTripInfo updatedTimestamp](self, "updatedTimestamp") >= 0xBB8 )
  {
    -[DLWMkcpRoundTripInfo setUpdatedTimestamp:](self, "setUpdatedTimestamp:", v4);
    -[DLWMkcpRoundTripInfo setRto:](self, "setRto:", v5);
  }
}
