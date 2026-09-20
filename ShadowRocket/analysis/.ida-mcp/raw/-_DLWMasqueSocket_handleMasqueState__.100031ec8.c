// -[DLWMasqueSocket handleMasqueState:] @ 0x100031ec8
void __cdecl -[DLWMasqueSocket handleMasqueState:](DLWMasqueSocket *self, SEL a2, int a3)
{
  unsigned __int64 sessionGeneration; // x21
  OS_dispatch_queue *v6; // x20
  _QWORD v7[6]; // [xsp+0h] [xbp-50h] BYREF

  if ( (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3
    && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)4 )
  {
    if ( a3 == 5 )
    {
      -[DLWMasqueSocket setSessionState:](self, "setSessionState:", 2);
      -[DLWLowSocket sendPendingPackets](self, "sendPendingPackets");
    }
    else if ( (unsigned int)(a3 - 7) <= 1 )
    {
      sessionGeneration = self->_sessionGeneration;
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v7[0] = _NSConcreteStackBlock;
      v7[1] = 3254779904LL;
      v7[2] = sub_100031FB0;
      v7[3] = &unk_100718800;
      v7[4] = self;
      v7[5] = sessionGeneration;
      dispatch_async((dispatch_queue_t)v6, v7);
      objc_release(v6);
    }
  }
}
