import pytest
from conftest import error_code

@pytest.mark.parametrize('scale,text',[(1,'1:1'),(0.5,'1:2'),(2,'2:1')])
def test_fields_and_view_scale(call,doc,scale,text):
    doc['view']['scale']=scale
    fields={'designation':'АБВГ.001','name':'Пластина','author':'Иванов','date':'2026-12-15'}
    reply,calls=call('set_title_block',{'document_id':'doc-1','fields':fields},{'document_id':'doc-1','fields':{**fields,'scale':text}})
    assert calls[-1]['arguments']['fields']['scale']==text
    assert reply['structuredContent']['fields']['name']=='Пластина'

@pytest.mark.parametrize('fields',[{'unknown':'x'},{'scale':'1:100'},{}])
def test_unknown_or_manual_scale(call,fields):
    reply,calls=call('set_title_block',{'document_id':'doc-1','fields':fields})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_fragment_stamp(call,doc):
    doc.update(kind='fragment',sheet=None)
    reply,calls=call('set_title_block',{'document_id':'doc-1','fields':{'name':'Деталь'}})
    assert error_code(reply)=='DOCUMENT_TYPE_MISMATCH'
    assert not calls
