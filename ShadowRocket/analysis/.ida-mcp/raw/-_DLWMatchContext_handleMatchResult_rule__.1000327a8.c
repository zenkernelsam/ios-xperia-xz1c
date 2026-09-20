// -[DLWMatchContext handleMatchResult:rule:] @ 0x1000327a8
void __cdecl -[DLWMatchContext handleMatchResult:rule:](DLWMatchContext *self, SEL a2, int a3, id a4)
{
  id v6; // x19
  DLWLogicalRuleMeta *meta; // x0
  __int64 v8; // x1
  DLWLogicalRuleMeta *WeakRetained; // x21
  void *v10; // x22
  DLWRuleManager *v11; // x23
  void *v12; // x23
  void *v13; // x23
  void *v14; // x23
  double v15; // d0

  v6 = objc_retain(a4);
  meta = self->_meta;
  if ( meta )
  {
    WeakRetained = objc_retain(meta);
  }
  else
  {
    WeakRetained = (DLWLogicalRuleMeta *)objc_loadWeakRetained((id *)&self->_owner);
    if ( !WeakRetained )
    {
      -[DLWMatchContext finish:](self, "finish:", 0);
      goto LABEL_11;
    }
  }
  if ( !a3 )
  {
LABEL_8:
    ++self->_index;
    -[DLWMatchContext drive](self, "drive");
    goto LABEL_10;
  }
  if ( a3 != 2 )
  {
    if ( !self->_resolved )
    {
      -[DLWMatchContext handleDNSWithMeta:rule:](self, "handleDNSWithMeta:rule:", WeakRetained, v6);
      goto LABEL_10;
    }
    goto LABEL_8;
  }
  v10 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult sourceManager](self->_result, "sourceManager"));
  objc_msgSend(v10, "setSourceManager:", v11);
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "description"));
  objc_msgSend(v10, "setQuery:", v12);
  objc_release(v12);
  objc_msgSend(v10, "setValue:", objc_msgSend(v6, "value"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "script"));
  objc_msgSend(v10, "setScript:", v13);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRuleMeta host](WeakRetained, "host"));
  objc_msgSend(v10, "maybeVpnWithHost:", v14);
  objc_release(v14);
  -[DLWLogicalRuleMeta matchTime](WeakRetained, "matchTime");
  objc_msgSend(v10, "setElapsed:", (unsigned int)v15);
  -[DLWMatchContext finish:](self, "finish:", v10);
  objc_release(v10);
LABEL_10:
  objc_release(WeakRetained);
LABEL_11:
  objc_release(v6);
}
