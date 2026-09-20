// -[DLWHysteriaSession waitForWritableSocket:] @ 0x10019ddb8 size=0x4c
void __cdecl -[DLWHysteriaSession waitForWritableSocket:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  objc_msgSend(v4, "setCanAcceptBytes:", 0);
  objc_msgSend(v4, "suspendWriteSource");
  objc_msgSend(v4, "resumeReadSource");
  objc_release(v4);
  -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
}