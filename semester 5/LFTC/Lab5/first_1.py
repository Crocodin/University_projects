
def generate_map(file_name: str) -> tuple[dict[str, list[str]], bool]:
  map_dict = {}
  has_epsilon = False
  with open(file_name, 'r') as f:
    while (line := f.readline()):
      prod, _, term = line.split()

      if term == 'eps':
        has_epsilon = True

      if prod not in map_dict:
        map_dict[prod] = []
      map_dict[prod].append(term)
  return map_dict, has_epsilon

def first_1(gram_map: dict[str, list[str]]) -> dict[str, set[str]]:
  first = {prod: set() for prod in gram_map}
  changed = True

  while changed:
    changed = False
    for st, dr in gram_map.items():
      for term in dr:
        value = term[0]
        if value not in gram_map: # terminal
          if value not in first[st]:
            first[st].add(value)
            changed = True
        else:
          aux_set = first[st].copy() 
          first[st] |= first[value]
          if aux_set != first[st]:
            changed = True

  return first
      
def generate(file_name: str) -> dict[str, set[str]]:
  gram, has_epsilon = generate_map(file_name)
  if has_epsilon:
    print("Grammar contains epsilon productions.")
    return {}
  return first_1(gram)
  

print(generate("gram.txt"))