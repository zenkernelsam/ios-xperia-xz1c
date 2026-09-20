// -[DLWQuicSocket initWithSocketQueue:] @ 0x10003cd38
DLWQuicSocket *__cdecl -[DLWQuicSocket initWithSocketQueue:](DLWQuicSocket *self, SEL a2, id a3)
{
  return -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:](
           self,
           "initWithDelegate:delegateQueue:socketQueue:",
           0,
           0,
           a3);
}
