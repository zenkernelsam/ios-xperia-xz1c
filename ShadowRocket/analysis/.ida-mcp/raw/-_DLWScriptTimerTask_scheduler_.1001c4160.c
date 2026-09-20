// -[DLWScriptTimerTask scheduler] @ 0x1001c4160
DLWScriptScheduler *__cdecl -[DLWScriptTimerTask scheduler](DLWScriptTimerTask *self, SEL a2)
{
  return (DLWScriptScheduler *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_scheduler));
}
