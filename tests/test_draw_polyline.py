import json
import pytest
from conftest import error_code

@pytest.mark.parametrize('points,closed',[([{'x':0,'y':0},{'x':100,'y':0}],False),([{'x':0,'y':0},{'x':100,'y':0},{'x':100,'y':60},{'x':0,'y':60}],True)])
def test_polyline(call,points,closed):
    args={'document_id':'doc-1','points':points,'closed':closed,'line_style':'solid'}
    result={'document_id':'doc-1','objects':[{'object_id':'p1','type':'polyline','geometry':{'points':points,'closed':closed},'line_style':'solid'}]}
    reply,calls=call('draw_polyline',args,result)
    assert reply['structuredContent']==result
    assert calls[-1]['arguments']==args

@pytest.mark.parametrize('points,closed',[([{'x':0,'y':0}],False),([{'x':0,'y':0},{'x':0,'y':0}],False),([{'x':0,'y':0},{'x':1,'y':0}],True)])
def test_invalid_polyline(call,points,closed):
    reply,calls=call('draw_polyline',{'document_id':'doc-1','points':points,'closed':closed,'line_style':'thin'})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_partial_failure(call):
    details={'created_objects':[{'object_id':'line-1','type':'line'}],'cleanup':{'attempted':True,'succeeded':False}}
    reply,_=call('draw_polyline',{'document_id':'doc-1','points':[{'x':0,'y':0},{'x':1,'y':1}],'closed':False,'line_style':'solid'},setup={'errors':{'draw_polyline':{'code':'PARTIAL_FAILURE','details':details}}})
    assert error_code(reply)=='PARTIAL_FAILURE'
    assert json.loads(reply['content'][0]['text'])['details']==details

def test_multiple_created_lines(call):
    points=[{'x':0,'y':0},{'x':1,'y':0},{'x':1,'y':1}]
    result={'document_id':'doc-1','objects':[{'object_id':f'l{i}','type':'line','geometry':{'start':a,'end':b},'line_style':'solid'} for i,(a,b) in enumerate(zip(points,points[1:]))]}
    reply,_=call('draw_polyline',{'document_id':'doc-1','points':points,'closed':False,'line_style':'solid'},result)
    assert len(reply['structuredContent']['objects'])==2
