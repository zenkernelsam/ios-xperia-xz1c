// -[DLWPacketTunnelProvider setNextWakeCronEvaluationTime:] @ 0x10018b698 size=0x10
void __cdecl -[DLWPacketTunnelProvider setNextWakeCronEvaluationTime:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        double a3)
{
  self->_nextWakeCronEvaluationTime = a3;
}