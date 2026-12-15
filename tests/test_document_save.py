import pytest
from conftest import error_code

@pytest.mark.parametrize('current,target,overwrite', [('/tmp/a.cdw',None,False),(None,'/tmp/new.cdw',False),('/tmp/a.cdw','/tmp/b.cdw',True)])
def test_save(call,doc,current,target,overwrite):
    doc['path']=current
    args={'document_id':'doc-1','overwrite':overwrite}
    if target: args['path']=target
    expected={'document_id':'doc-1','path':target or current}
    reply,calls=call('document_save',args,expected,'save_document',{'paths':['/tmp/a.cdw','/tmp/b.cdw']})
    assert reply['structuredContent']==expected
    assert calls[-1]['arguments']['path']==expected['path']

def test_new_requires_path(call):
    reply,calls=call('document_save',{'document_id':'doc-1'})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_no_overwrite(call):
    reply,calls=call('document_save',{'document_id':'doc-1','path':'/tmp/b.cdw'},setup={'paths':['/tmp/b.cdw']})
    assert error_code(reply)=='FILE_EXISTS'
    assert not calls

def test_save_sdk_failure(call):
    reply,_=call('document_save',{'document_id':'doc-1','path':'/tmp/a.cdw'},setup={'errors':{'save_document':{'code':'SAVE_FAILED'}}})
    assert error_code(reply)=='SAVE_FAILED'
