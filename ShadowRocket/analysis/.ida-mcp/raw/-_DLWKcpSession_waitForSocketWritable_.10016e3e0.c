// -[DLWKcpSession waitForSocketWritable] @ 0x10016e3e0 size=0x18
void __cdecl -[DLWKcpSession waitForSocketWritable](DLWKcpSession *self, SEL a2)
{
  self->flags &= ~8u;
  -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
}