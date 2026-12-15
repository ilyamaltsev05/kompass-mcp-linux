import pytest
from conftest import error_code

ARGS={'document_id':'doc-1','outer':['outer'],'inner':[['hole']],'angle_deg':45,'spacing':3}

def poly(id,points,closed=True):
    return {'document_id':'doc-1','object_id':id,'type':'polyline','geometry':{'points':[{'x':x,'y':y} for x,y in points],'closed':closed}}

def objects():
    return {'outer':poly('outer',[(0,0),(60,0),(60,40),(0,40)]),'hole':poly('hole',[(20,15),(40,15),(40,25),(20,25)])}

def result(args):
    return {'document_id':'doc-1','objects':[{'object_id':'h1','type':'hatch','geometry':{k:args[k] for k in ('outer','inner','angle_deg','spacing')}}]}

def test_hole(call):
    reply,calls=call('add_hatch',ARGS,result(ARGS),setup={'objects':objects()})
    assert reply['structuredContent']==result(ARGS)
    assert len(calls[-1]['arguments']['resolved_contours'])==2
    assert len(calls[-1]['arguments']['resolved_contours'][0])==4

@pytest.mark.parametrize('bad',[poly('outer',[(0,0),(60,0),(60,40)],False),poly('outer',[(0,0),(60,40),(60,0),(0,40)])])
def test_bad_boundary(call,bad):
    items=objects(); items['outer']=bad
    reply,calls=call('add_hatch',ARGS,setup={'objects':items})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

@pytest.mark.parametrize('points', [[(70,0),(80,0),(80,10),(70,10)],[(0,10),(10,10),(10,20),(0,20)],[(50,10),(70,10),(70,20),(50,20)]])
def test_outside_touching_crossing_hole(call,points):
    items=objects(); items['hole']=poly('hole',points)
    reply,calls=call('add_hatch',ARGS,setup={'objects':items})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_circle_boundaries(call):
    items={id:{'document_id':'doc-1','object_id':id,'type':'circle','geometry':{'center':{'x':0,'y':0},'radius':r}} for id,r in [('outer',30),('hole',5)]}
    reply,_=call('add_hatch',ARGS,result(ARGS),setup={'objects':items})
    assert reply['isError'] is False

def test_nested_holes(call):
    items=objects(); items['hole2']=poly('hole2',[(25,18),(35,18),(35,22),(25,22)])
    reply,calls=call('add_hatch',{**ARGS,'inner':[['hole'],['hole2']]},setup={'objects':items})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_unordered_lines_and_arcs_capsule(call):
    items={
        'bottom':{'type':'line','geometry':{'start':{'x':15,'y':0},'end':{'x':65,'y':0}}},
        'top':{'type':'line','geometry':{'start':{'x':15,'y':30},'end':{'x':65,'y':30}}},
        'right':{'type':'arc','geometry':{'center':{'x':65,'y':15},'radius':15,'start_angle_deg':270,'sweep_angle_deg':180}},
        'left':{'type':'arc','geometry':{'center':{'x':15,'y':15},'radius':15,'start_angle_deg':90,'sweep_angle_deg':180}},
        'hole':{'type':'circle','geometry':{'center':{'x':40,'y':15},'radius':5}},
    }
    items={id:{**item,'document_id':'doc-1','object_id':id} for id,item in items.items()}
    args={**ARGS,'outer':['bottom','left','top','right']}
    reply,calls=call('add_hatch',args,result(args),setup={'objects':items})
    assert reply['isError'] is False
    assert len(calls[-1]['arguments']['resolved_contours'][0])==4

def test_arc_self_intersection(call):
    # Upper semicircle closed by a two-segment path crossing the circle twice.
    items={
        'arc':{'type':'arc','geometry':{'center':{'x':0,'y':0},'radius':10,'start_angle_deg':0,'sweep_angle_deg':180}},
        'path':poly('path',[(-10,0),(0,20),(10,0)],False),
    }
    items={id:{**item,'document_id':'doc-1','object_id':id} for id,item in items.items()}
    args={**ARGS,'outer':['arc','path'],'inner':[]}
    reply,calls=call('add_hatch',args,setup={'objects':items})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_foreign_object(call):
    items=objects(); items['hole']['document_id']='doc-2'
    reply,calls=call('add_hatch',ARGS,setup={'objects':items})
    assert error_code(reply)=='OBJECT_NOT_FOUND'
    assert not calls
