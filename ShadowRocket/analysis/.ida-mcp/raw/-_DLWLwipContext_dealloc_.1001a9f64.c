// -[DLWLwipContext dealloc] @ 0x1001a9f64
void __cdecl -[DLWLwipContext dealloc](DLWLwipContext *self, SEL a2)
{
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x20
  __int64 v4; // x0
  __int64 v5; // x1
  OS_dispatch_queue *v6; // x20
  objc_super v7; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  os_unfair_lock_lock(&self->_tcpFlowLock);
  tcpFlowSet = self->_tcpFlowSet;
  self->_tcpFlowSet = 0;
  self->_tcpFlowTrackingEnabled = 0;
  self->_tcpFlowSetHasEntries = 0;
  self->_tcpFlowLastRefresh = 0;
  os_unfair_lock_unlock(&self->_tcpFlowLock);
  free(tcpFlowSet);
  if ( (unsigned int)sub_1000B8268(v4, v5) )
  {
    -[DLWLwipContext teardownNetif](self, "teardownNetif");
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001AA038;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v6, block);
    objc_release(v6);
  }
  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWLwipContext;
  -[DLWLwipContext dealloc](&v7, "dealloc");
}
