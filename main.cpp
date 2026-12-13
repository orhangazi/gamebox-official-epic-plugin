#include "EpicDownloadProgress.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUrlQuery>
#include <QRegularExpression>
#include <cstdio>
#include <windows.h>

namespace {
using Json = QJsonObject;
Json readObject(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}
void send(Json message) {
    message["jsonrpc"]="2.0";
    const auto line=QJsonDocument(message).toJson(QJsonDocument::Compact)+'\n';
    fwrite(line.constData(),1,line.size(),stdout);
    fflush(stdout);
}
Json snapshot(const QString &dir) {
    const auto user=readObject(dir+"/user.json");
    const auto installs=readObject(dir+"/installed.json");
    Json games;
    for (auto it=installs.begin();it!=installs.end();++it) {
        const auto item=it.value().toObject();
        games[it.key()]=Json{{"path",item["install_path"].toString()},{"bytes",item["install_size"].toInteger()}};
    }
    return {{"account",user["account_id"].toString()},{"installed",games}};
}
}

int main(int argc,char **argv) {
    QCoreApplication app(argc,argv);
    // stdin stays open for control notifications while a download is running.
    setvbuf(stdin,nullptr,_IONBF,0);
    char line[65536];
    if (!fgets(line,sizeof(line),stdin)) return 1;
    const auto req=QJsonDocument::fromJson(line).object();
    const auto id=req.value("id");
    const auto method=req["method"].toString();
    const auto params=req["params"].toObject();
    auto reply=[id](Json result) { send({{"id",id},{"result",result}}); return 0; };
    auto error=[id](int code,QString message) {
        send({{"id",id},{"error",Json{{"code",code},{"message",message}}}});
        return 1;
    };
    if (req["jsonrpc"]!="2.0" || !id.isDouble()) return error(-32600,"Invalid request");
    const auto dir=qEnvironmentVariable("GAMEBOX_PLUGIN_DATA");
    if (!QDir::isAbsolutePath(dir) || !QDir().mkpath(dir)) return error(-32001,"Data directory unavailable");
    const auto state=snapshot(dir);
    const auto account=state["account"].toString();
    if (method=="initialize") {
        QUrl login("https://www.epicgames.com/id/login");
        QUrlQuery query;
        query.addQueryItem("redirectUrl","https://www.epicgames.com/id/api/redirect?clientId=34a02cf8f4414e29b15921876da36f9a&responseType=code");
        login.setQuery(query);
        auto result=state;
        result["loginUrl"]=login.toString(QUrl::FullyEncoded);
        result["apiVersion"]=1;
        return reply(result);
    }
    if (method=="getAccount" || method=="getInstalledGames") return reply(state);
    if (method=="logout") {
        QFile file(dir+"/user.json");
        if (file.exists() && !file.remove()) return error(-32002,"Logout failed");
        return reply(snapshot(dir));
    }
    const auto game=params["gameId"].toString();
    const bool download=method=="install" || method=="verify" || method=="resumeDownload";
    QStringList args;
    if (method=="authenticate") {
        const auto code=params["code"].toString();
        if (!account.isEmpty() || !QRegularExpression("^[a-fA-F0-9]{32}$").match(code).hasMatch())
            return error(-32602,"Invalid authorization");
        args={"auth","--code",code};
    } else if (method=="getLibrary") {
        if (account.isEmpty()) return error(-32003,"Login required");
        args={"list","--json"};
    } else {
        if (game.isEmpty() || game.startsWith('-') || game.contains(QChar::Null)) return error(-32602,"Invalid game");
        if (account.isEmpty() || params["account"].toString()!=account) return error(-32003,"Account mismatch");
        if (download) {
            const auto path=params["installPath"].toString();
            if (!QDir::isAbsolutePath(path)) return error(-32602,"Invalid path");
            args={"-y","install",game,"--skip-dlcs","--skip-sdl","--base-path",path};
            if (method=="verify" || params["repair"].toBool()) args.append("--repair");
        } else if (method=="getDownloadSize") args={"info",game,"--json"};
        else if (method=="launch") args={"launch",game};
        else if (method=="uninstall") args={"-y","uninstall",game};
        else return error(-32601,"Unknown method");
    }

    QProcess cli;
    auto env=QProcessEnvironment::systemEnvironment();
    env.insert("LEGENDARY_CONFIG_PATH",dir);
    env.insert("PYTHONIOENCODING","utf-8");
    cli.setProcessEnvironment(env);
    cli.setProgram(app.applicationDirPath()+"/dependencies/legendary.exe");
    cli.setArguments(args);
    cli.setStandardInputFile(QProcess::nullDevice());
    cli.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *p){p->flags|=CREATE_NO_WINDOW;});
    if (method=="launch") {
        cli.setStandardOutputFile(QProcess::nullDevice());
        cli.setStandardErrorFile(QProcess::nullDevice());
        if (!cli.startDetached()) return error(-32004,"Launch failed");
        return reply({});
    }
    QByteArray out,err,body;
    QVariantMap progress;
    auto drain=[&] {
        const auto data=cli.readAllStandardOutput(),logs=cli.readAllStandardError();
        if (!download) {
            if (method=="getLibrary" || method=="getDownloadSize") body+=data;
            return;
        }
        const bool changed=readEpicDownloadLines(out,data,progress);
        if (readEpicDownloadLines(err,logs,progress) || changed) {
            Json event{{"downloadId",params.value("downloadId")},{"status","downloading"}};
            for (const auto &key : progress.keys()) {
                const auto name=key=="percent"?"progress":key=="total"?"totalBytes":key=="received"?"downloadedBytes":"speedBytes";
                event[name]=progress[key].toDouble();
            }
            send({{"method","downloadProgress"},{"params",event}});
        }
    };
    cli.start();
    if (!cli.waitForStarted()) return error(-32005,"Helper unavailable");
    while (cli.state()!=QProcess::NotRunning) {
        cli.waitForFinished(150);
        drain();
        DWORD available=0;
        if (download && PeekNamedPipe(GetStdHandle(STD_INPUT_HANDLE),nullptr,0,nullptr,&available,nullptr)
            && available && fgets(line,sizeof(line),stdin)) {
            const auto control=QJsonDocument::fromJson(line).object();
            const auto action=control["method"].toString();
            if (control["jsonrpc"]=="2.0" && !control.contains("id")
                && control["params"].toObject()["downloadId"]==params.value("downloadId")
                && (action=="pauseDownload" || action=="cancelDownload")) {
                cli.kill();
                cli.waitForFinished(1000);
                return reply({{"stopped",true}});
            }
        }
        if (body.size()>32*1024*1024) { cli.kill(); return error(-32006,"Response too large"); }
    }
    drain();
    if (cli.exitStatus()!=QProcess::NormalExit || cli.exitCode()!=0) return error(-32007,"Epic operation failed");
    auto result=snapshot(dir);
    if (method=="getDownloadSize") {
        const auto manifest=QJsonDocument::fromJson(body).object()["manifest"].toObject();
        return reply({{"bytes",manifest["download_size"].toInteger()}});
    }
    if (method=="getLibrary") {
        const auto doc=QJsonDocument::fromJson(body);
        if (!doc.isArray() || result["account"]!=account) return error(-32008,"Invalid library");
        QJsonArray games;
        for (const auto &value : doc.array()) {
            const auto item=value.toObject();
            if (item["app_name"].toString().isEmpty() || item["app_title"].toString().isEmpty())
                return error(-32008,"Invalid game");
            games.append(Json{{"app_id",item["app_name"]},{"name",item["app_title"]},
                              {"external_uid",item["metadata"].toObject()["id"]}});
        }
        result["games"]=games;
    }
    return reply(result);
}
