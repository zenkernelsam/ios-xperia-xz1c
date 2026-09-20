// -[DLWPolicyGroup isLoadBalance] @ 0x10005b3ec
bool __cdecl -[DLWPolicyGroup isLoadBalance](DLWPolicyGroup *self, SEL a2)
{
  DLWPolicyGroup *v2; // x19
  void *v3; // x20

  v2 = self;
  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSString copy](v2->_type, "copy");
  os_unfair_lock_unlock(&v2->_lock);
  LOBYTE(v2) = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("load-balance"));
  objc_release(v3);
  return (char)v2;
}
