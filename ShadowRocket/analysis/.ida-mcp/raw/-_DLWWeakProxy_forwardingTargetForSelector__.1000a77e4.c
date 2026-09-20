// -[DLWWeakProxy forwardingTargetForSelector:] @ 0x1000a77e4
id __cdecl -[DLWWeakProxy forwardingTargetForSelector:](DLWWeakProxy *self, SEL a2, SEL a3)
{
  return objc_autoreleaseReturnValue(objc_loadWeakRetained(&self->_target));
}
