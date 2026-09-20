// -[DLWMatchContext drive] @ 0x1000323c0
void __cdecl -[DLWMatchContext drive](DLWMatchContext *self, SEL a2)
{
  DLWLogicalRuleMeta *meta; // x0
  DLWLogicalRuleMeta *WeakRetained; // x19
  NSArray *v5; // x20
  DLWRuleResult *v6; // x22
  unsigned __int64 index; // x23
  id v8; // x23
  unsigned int v9; // w24
  __int64 v10; // x1
  int v11; // w8
  void *v12; // x23
  double v13; // d0
  void *v14; // x24
  DLWRuleManager *v15; // x25
  void *v16; // x25
  void *v17; // x25
  void *v18; // x25
  double v19; // d0
  _QWORD v20[5]; // [xsp+0h] [xbp-E0h] BYREF
  id v21; // [xsp+28h] [xbp-B8h]
  __int64 *v22; // [xsp+30h] [xbp-B0h]
  __int64 *v23; // [xsp+38h] [xbp-A8h]
  __int64 v24; // [xsp+40h] [xbp-A0h] BYREF
  __int64 *v25; // [xsp+48h] [xbp-98h]
  __int64 v26; // [xsp+50h] [xbp-90h]
  char v27; // [xsp+58h] [xbp-88h]
  __int64 v28; // [xsp+60h] [xbp-80h] BYREF
  __int64 *v29; // [xsp+68h] [xbp-78h]
  __int64 v30; // [xsp+70h] [xbp-70h]
  int v31; // [xsp+78h] [xbp-68h]

  while ( 1 )
  {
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
        return;
      }
    }
    v5 = objc_retain(self->_rules);
    v6 = objc_retain(self->_result);
    index = self->_index;
    if ( index >= -[NSArray count](v5, "count") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRuleMeta host](WeakRetained, "host"));
      -[DLWRuleResult maybeVpnWithHost:](v6, "maybeVpnWithHost:", v12);
      objc_release(v12);
      -[DLWLogicalRuleMeta matchTime](WeakRetained, "matchTime");
      -[DLWRuleResult setElapsed:](v6, "setElapsed:", (unsigned int)v13);
      -[DLWMatchContext finish:](self, "finish:", v6);
      goto LABEL_19;
    }
    v8 = objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndexedSubscript:](v5, "objectAtIndexedSubscript:", self->_index));
    v9 = -[DLWRuleResult order](v6, "order");
    if ( v9 < (unsigned int)objc_msgSend(v8, "order") )
    {
      ++self->_index;
      goto LABEL_12;
    }
    v28 = 0;
    v29 = &v28;
    v30 = 0x2020000000LL;
    v31 = 0;
    v24 = 0;
    v25 = &v24;
    v26 = 0x2020000000LL;
    v27 = 0;
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_100032768;
    v20[3] = &unk_1007191E0;
    v22 = &v24;
    v23 = &v28;
    v20[4] = self;
    v8 = objc_retain(v8);
    v21 = v8;
    objc_msgSend(v8, "matchWithMeta:block:", WeakRetained, v20);
    if ( *((_BYTE *)v25 + 24) != 1 )
    {
      *((_BYTE *)v25 + 24) = 1;
      goto LABEL_18;
    }
    v11 = *((_DWORD *)v29 + 6);
    if ( v11 )
    {
      if ( v11 == 2 )
      {
        v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v10);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult sourceManager](v6, "sourceManager"));
        objc_msgSend(v14, "setSourceManager:", v15);
        objc_release(v15);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "description"));
        objc_msgSend(v14, "setQuery:", v16);
        objc_release(v16);
        objc_msgSend(v14, "setValue:", objc_msgSend(v8, "value"));
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "script"));
        objc_msgSend(v14, "setScript:", v17);
        objc_release(v17);
        v18 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRuleMeta host](WeakRetained, "host"));
        objc_msgSend(v14, "maybeVpnWithHost:", v18);
        objc_release(v18);
        -[DLWLogicalRuleMeta matchTime](WeakRetained, "matchTime");
        objc_msgSend(v14, "setElapsed:", (unsigned int)v19);
        -[DLWMatchContext finish:](self, "finish:", v14);
        objc_release(v14);
        goto LABEL_18;
      }
      if ( !self->_resolved )
        break;
    }
    ++self->_index;
    objc_release(v21);
    _Block_object_dispose(&v24, 8);
    _Block_object_dispose(&v28, 8);
LABEL_12:
    objc_release(v8);
    objc_release(v6);
    objc_release(v5);
    objc_release(WeakRetained);
  }
  -[DLWMatchContext handleDNSWithMeta:rule:](self, "handleDNSWithMeta:rule:", WeakRetained, v8);
LABEL_18:
  objc_release(v21);
  _Block_object_dispose(&v24, 8);
  _Block_object_dispose(&v28, 8);
  objc_release(v8);
LABEL_19:
  objc_release(v6);
  objc_release(v5);
  objc_release(WeakRetained);
}
