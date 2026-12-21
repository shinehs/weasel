-- Only rank complete pinyin matches. Keep ties in engine order and skip
-- shortcuts and partial matches. Use the existing user dictionary, no key log.
local function emit(head, ranked)
  table.sort(ranked, function(a, b)
    if a.count == b.count then return a.pos < b.pos end
    return a.count > b.count
  end)
  local j = 0
  for _, row in ipairs(head) do
    if row.count then
      j = j + 1
      yield(ranked[j].cand)
    else
      yield(row.cand)
    end
  end
end

return function(input, env)
  local limit = #env.engine.context.input
  local head, ranked = {}, {}
  for cand in input:iter() do
    if head and #head == 32 then
      emit(head, ranked)
      head = nil
      yield(cand)
    elseif head then
      local row = { cand = cand, pos = #head + 1 }
      head[row.pos] = row
      local g = cand:get_genuine()
      if g._end == limit and (g.type == "user_phrase" or g.type == "phrase") then
        local phrase = g:to_phrase()
        if phrase then
          row.count = phrase.entry.commit_count
          ranked[#ranked + 1] = row
        end
      end
    else
      yield(cand)
    end
  end
  if head then emit(head, ranked) end
end
