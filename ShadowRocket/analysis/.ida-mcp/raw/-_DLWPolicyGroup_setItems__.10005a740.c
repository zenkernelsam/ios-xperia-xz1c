// -[DLWPolicyGroup setItems:] @ 0x10005a740
void __cdecl -[DLWPolicyGroup setItems:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x1

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_msgSend(v4, "copy");
  objc_release(v4);
  if ( v5 )
    v6 = v5;
  else
    v6 = (void *)__NSArray0__;
  objc_storeStrong((id *)&self->items, v6);
  objc_release(v5);
  -[DLWPolicyGroup setLastItems:](self, "setLastItems:", 0);
  os_unfair_lock_unlock(&self->_lock);
}
