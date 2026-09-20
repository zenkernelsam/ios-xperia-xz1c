// -[DLWGroupTester isProxyPolicy] @ 0x100163c30
bool __cdecl -[DLWGroupTester isProxyPolicy](DLWGroupTester *self, SEL a2)
{
  DLWPolicyGroup **p_policyGroup; // x20
  id WeakRetained; // x21
  DLWGroup **p_group; // x0
  id v6; // x19
  void *v7; // x20
  void *v8; // x22

  p_policyGroup = &self->_policyGroup;
  WeakRetained = objc_loadWeakRetained((id *)&self->_policyGroup);
  if ( WeakRetained )
    p_group = (DLWGroup **)p_policyGroup;
  else
    p_group = &self->_group;
  v6 = objc_loadWeakRetained((id *)p_group);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "name"));
  v8 = objc_msgSend(CFSTR("PROXY"), "caseInsensitiveCompare:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(WeakRetained);
  return v8 == 0;
}
