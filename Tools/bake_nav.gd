extends SceneTree
func _init() -> void:
	var m: NavigationMesh = load("res://map/nav.res"); var v := m.get_vertices(); var f := FileAccess.open(OS.get_cmdline_user_args()[0], FileAccess.WRITE)
	f.store_32(v.size()); f.store_32(m.get_polygon_count())
	for p in v: f.store_float(p.x); f.store_float(p.y); f.store_float(p.z)
	for i in m.get_polygon_count(): var q := m.get_polygon(i); f.store_32(q.size()); for k in q: f.store_32(k)
	f.close(); print("вершин ", v.size(), " граней ", m.get_polygon_count(), " радиус ", m.agent_radius, " рост ", m.agent_height); quit()
