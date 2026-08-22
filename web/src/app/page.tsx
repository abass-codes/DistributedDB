export default function Home() {
  return (
    <main className="min-h-screen bg-slate-950 text-slate-100">
      <div className="mx-auto flex min-h-screen max-w-5xl flex-col justify-center px-8">
        <p className="mb-4 text-sm font-semibold uppercase tracking-[0.3em] text-slate-400">
          DistributedDB
        </p>

        <h1 className="max-w-3xl text-5xl font-semibold tracking-tight">
          Distributed database operations console
        </h1>

        <p className="mt-6 max-w-2xl text-lg leading-8 text-slate-400">
          Cluster topology, replication, shards, health, performance, and
          operational controls will appear here as the corresponding database
          capabilities are implemented.
        </p>

        <div className="mt-10 inline-flex w-fit rounded-full border border-slate-700 px-4 py-2 text-sm">
          Foundation status: operational
        </div>
      </div>
    </main>
  );
}
