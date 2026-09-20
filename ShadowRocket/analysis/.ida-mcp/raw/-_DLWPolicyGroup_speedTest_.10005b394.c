// -[DLWPolicyGroup speedTest] @ 0x10005b394
bool __cdecl -[DLWPolicyGroup speedTest](DLWPolicyGroup *self, SEL a2)
{
  DLWPolicyGroup *v2; // x19
  void *v3; // x20

  v2 = self;
  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSString copy](v2->_type, "copy");
  os_unfair_lock_unlock(&v2->_lock);
  LOBYTE(v2) = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("select"));
  objc_release(v3);
  return (unsigned __int8)v2 ^ 1;
}
