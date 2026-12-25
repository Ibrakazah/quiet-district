#include "QdData.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

using FArr = TArray<TSharedPtr<FJsonValue>>;
static std::string Str(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
static qd::V Vec(const FArr& A) { return A.Num() < 3 ? qd::V() : qd::V(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber()); }
static qd::V Vec(const TSharedPtr<FJsonObject>& O, const TCHAR* K) { return Vec(O->GetArrayField(K)); }
static TSharedPtr<FJsonObject> Json(const FString& File)
{
	FString Text; TSharedPtr<FJsonObject> O;
	if (FFileHelper::LoadFileToString(Text, *File)) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O);
	if (!O) UE_LOG(LogTemp, Error, TEXT("QD не прочитан %s"), *File);
	return O;
}

const FQdData& FQdData::Get() { static FQdData* D = nullptr; if (!D) { D = new FQdData; D->bOk = D->Load(); } return *D; }

bool FQdData::Load()
{
	const FString Dir = FPaths::ProjectContentDir() / TEXT("Data"); TArray<uint8> Bin;
	if (!FFileHelper::LoadFileToArray(Bin, *(Dir / TEXT("collision.bin"))) || !World.Load(Bin.GetData(), Bin.Num())) { UE_LOG(LogTemp, Error, TEXT("QD нет столкновений города")); return false; }
	Bin.Reset(); if (!FFileHelper::LoadFileToArray(Bin, *(Dir / TEXT("nav.bin"))) || !Nav.Load(Bin.GetData(), size_t(Bin.Num()))) { UE_LOG(LogTemp, Error, TEXT("QD нет карты путей")); return false; }
	Bin.Reset(); if (!FFileHelper::LoadFileToArray(Bin, *(Dir / TEXT("people.bin")))) { UE_LOG(LogTemp, Error, TEXT("QD нет people.bin")); return false; }
	Keys.resize(Bin.Num() / 4); FMemory::Memcpy(Keys.data(), Bin.GetData(), Keys.size() * 4);
	const TSharedPtr<FJsonObject> P = Json(Dir / TEXT("people.json")), M = Json(Dir / TEXT("meta.json")); if (!P || !M) return false;

	const FArr& Par = P->GetArrayField(TEXT("parents")); if (Par.Num() != qd::BONES) return false;
	for (const auto& W : P->GetObjectField(TEXT("people"))->Values)
	{
		const TSharedPtr<FJsonObject> O = W.Value->AsObject(); qd::Rig& R = People[Str(FString(*W.Key))]; R.keys = &Keys; R.fps = P->GetNumberField(TEXT("fps")); const FArr &Qs = O->GetArrayField(TEXT("rest_q")), &Ps = O->GetArrayField(TEXT("rest_p")); if (Qs.Num() != qd::BONES || Ps.Num() != qd::BONES) return false;
		for (int i = 0; i < qd::BONES; i++) { const FArr& Q = Qs[i]->AsArray(); if (Q.Num() < 4) return false; R.parent[i] = int(Par[i]->AsNumber()); if (R.parent[i] < -1 || R.parent[i] >= i) return false; R.rest[i].q = qd::Q(Q[0]->AsNumber(), Q[1]->AsNumber(), Q[2]->AsNumber(), Q[3]->AsNumber()); R.rest[i].p = Vec(Ps[i]->AsArray()); }
		for (const auto& C : O->GetObjectField(TEXT("clips"))->Values)
		{
			const TSharedPtr<FJsonObject> K = C.Value->AsObject(); qd::Clip c; c.at = int(K->GetNumberField(TEXT("at"))); c.frames = int(K->GetNumberField(TEXT("frames"))); c.len = K->GetNumberField(TEXT("len")); c.loop = K->GetBoolField(TEXT("loop"));
			if (size_t(c.at) + size_t(c.frames) * (qd::BONES * 4 + 3) > Keys.size()) { UE_LOG(LogTemp, Error, TEXT("QD движение вне файла")); return false; }
			R.clips[Str(FString(*C.Key))] = c;
		}
		R.Finish();
	}
	for (const auto& V : M->GetArrayField(TEXT("climbs"))) { const TSharedPtr<FJsonObject> O = V->AsObject(); const FArr& N = O->GetArrayField(TEXT("n")); Pipes.push_back({Vec(O, TEXT("a")), Vec(O, TEXT("b")), qd::V(N[0]->AsNumber(), 0, N[1]->AsNumber()), Vec(O, TEXT("edge")), O->GetStringField(TEXT("k")) != TEXT("pipe")}); }
	for (const auto& V : M->GetArrayField(TEXT("lines"))) Lines.push_back({Vec(V->AsObject(), TEXT("a")), Vec(V->AsObject(), TEXT("b"))});
	for (const auto& V : M->GetArrayField(TEXT("softLandings"))) Soft.push_back({Vec(V->AsObject(), TEXT("min")), Vec(V->AsObject(), TEXT("max"))});
	for (const auto& V : M->GetArrayField(TEXT("routes")))
	{
		const TSharedPtr<FJsonObject> O = V->AsObject(); qd::Route R; R.name = Str(O->GetStringField(TEXT("name"))); for (const auto& Q : O->GetArrayField(TEXT("points"))) R.at.push_back(Vec(Q->AsArray()));
		const FArr* Mv = nullptr; R.named = O->TryGetArrayField(TEXT("moves"), Mv); R.how.assign(R.at.size(), "");
		if (Mv) for (int i = 0; i < Mv->Num() && size_t(i) + 1 < R.how.size(); i++) R.how[i + 1] = Str((*Mv)[i]->AsString());
		Routes.push_back(R);
	}
	const TSharedPtr<FJsonObject> S = M->GetObjectField(TEXT("spawn")); Spawn = Vec(S, TEXT("position")); SpawnYaw = S->GetNumberField(TEXT("yaw")); if (!M->TryGetNumberField(TEXT("killY"), KillY)) return false; Safe = Vec(M->GetObjectField(TEXT("marks")), TEXT("safe"));
	const FArr* Hs = nullptr; if (M->GetObjectField(TEXT("marks"))->TryGetArrayField(TEXT("homes"), Hs)) for (const auto& V : *Hs) { const TSharedPtr<FJsonObject> O = V->AsObject(); qd::Home H; H.lo = Vec(O, TEXT("lo")); H.hi = Vec(O, TEXT("hi")); H.out = Vec(O, TEXT("out")); H.bed = Vec(O, TEXT("bed")); H.lamp = Vec(O, TEXT("lamp")); H.uv = Vec(O, TEXT("uv")); H.man = Vec(O, TEXT("man")); H.yaw = O->GetNumberField(TEXT("yaw")); Homes.push_back(H); }
	Loot = qd::PlaceLoot(World, Nav, Homes); qd::Solid(World, Loot, Homes); World.Build(); UE_LOG(LogTemp, Display, TEXT("QD ящиков %d, мелочи %d, жилых домов %d"), int(Loot.boxes.size()), int(Loot.drops.size()), int(Homes.size()));
	UE_LOG(LogTemp, Display, TEXT("QD треугольников %d, людей %d, труб %d, маршрутов %d"), int(World.Count()), int(People.size()), int(Pipes.size()), int(Routes.size()));
	return People.count("player") > 0;
}
